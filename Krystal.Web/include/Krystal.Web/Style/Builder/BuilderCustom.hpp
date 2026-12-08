/*
 * Copyright (C) 2013-2014 Google Inc. All rights reserved.
 * Copyright (C) 2014-2022 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Cascade/Builder/BuilderStateInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Color/Specified/ColorOrAuto.hpp"
#include "Krystal.Web/Css/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/Css/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterDirectives.hpp"
#include "Krystal.Web/Css/Properties/PropertySpecified.hpp"
#include "Krystal.Web/Css/Values/Computed/CoordinatedValueListValue.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Internals/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedKeyword.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueIdMappings.hpp"
#include "Krystal.Web/Css/Values/Internals/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Css/Viewport/Specified/Zoom.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/Style/CounterDirectives.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::style
{
#define KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(property)                                                      \
  static void ApplyInherit##property(BuilderState &) noexcept;                                               \
  static void ApplyInitial##property(BuilderState &) noexcept;                                               \
  static void ApplyValue##property(BuilderState &,                                                           \
                                   const css::PropertySpecified<css::PropertyId::property> &) noexcept

  /// @brief A copy of the parent's value, for the setters that take it over.
  template <typename T>
  KRYS_NODISCARD inline T ForwardInheritedValue(const T &value) noexcept
  {
    return value;
  }

  // Note that we assume the CSS parser only allows valid values.
  class BuilderCustom
  {
  public:
    // Custom handling of inherit, initial and value setting.
    // FIXME: <https://webkit.org/b/212506> Teach makeprop.pl to generate setters for hasExplicitlySet* flags
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(BorderBottomLeftRadius);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(BorderBottomRightRadius);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(BorderTopLeftRadius);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(BorderTopRightRadius);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(CaretColor);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(Color);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(CounterIncrement);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(CounterReset);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(CounterSet);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(Fill);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(FontFamily);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(FontSize);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(LetterSpacing);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(PaddingBottom);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(PaddingLeft);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(PaddingRight);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(PaddingTop);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(Stroke);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(WordSpacing);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(Zoom);

    // Custom handling of initial setting only.
    static void ApplyInitialBorderTopWidth(BuilderState &) noexcept;

    static void ApplyInitialBorderRightWidth(BuilderState &) noexcept;

    static void ApplyInitialBorderBottomWidth(BuilderState &) noexcept;

    static void ApplyInitialBorderLeftWidth(BuilderState &) noexcept;

    static void ApplyInitialOutlineWidth(BuilderState &) noexcept;

    static void ApplyInitialColumnRuleWidth(BuilderState &) noexcept;

    // Custom handling of value setting only.
    static void ApplyValueDirection(BuilderState &, const css::specified::DirectionKeyword &) noexcept;

    static void ApplyValueTextOrientation(BuilderState &,
                                          const css::specified::TextOrientationKeyword &) noexcept;

    static void ApplyValueWritingMode(BuilderState &, const css::specified::WritingModeKeyword &) noexcept;

    static void ApplyValueColorScheme(BuilderState &, const css::specified::ColorScheme &) noexcept;

    static void ApplyValueStrokeWidth(BuilderState &, const css::specified::StrokeWidth &) noexcept;

    static void ApplyValueStrokeColor(BuilderState &, const css::specified::Color &) noexcept;

    /// @brief Applies what the system font @p keyword, set by a `font` shorthand such as `font: caption`,
    /// sets the longhand @p id to; returns false for the longhands it leaves at their initial value.
    KRYS_NODISCARD static bool ApplySystemFont(css::PropertyId id, BuilderState &,
                                               css::ValueId keyword) noexcept;

  private:
    static void ResetUsedZoom(BuilderState &) noexcept;

    static void SetFontFamilies(BuilderState &, css::computed::FontFamilies) noexcept;

    using CounterList = List<CounterDirective> CounterDirectiveLists::*;

    static void ApplyInitialCounter(BuilderState &, CounterList) noexcept;

    static void ApplyInheritCounter(BuilderState &, CounterList) noexcept;

    static void ApplyValueCounter(BuilderState &, CounterList,
                                  const css::specified::CounterDirectives &) noexcept;

    KRYS_NODISCARD static float LargerFontSize(float size) noexcept;

    KRYS_NODISCARD static float SmallerFontSize(float size) noexcept;

    KRYS_NODISCARD static float DetermineRubyTextSizeMultiplier(BuilderState &) noexcept;

    KRYS_NODISCARD static float DetermineMathDepthScale(BuilderState &) noexcept;
  };

  // MARK: - CoordinatedValueList Utilities

  template <auto propertyID, auto listMutableGetter, typename ListType>
  void ApplyInitialCoordinatedValueListProperty(BuilderState &builderState) noexcept
  {
    using PropertyAccessor = CoordinatedValueListPropertyAccessor<propertyID>;

    auto &list = (builderState.Style().*listMutableGetter)();
    krys_debug_assert(list.ComputedLength() > 0);

    PropertyAccessor {list[0]}.Set(PropertyAccessor::Initial());

    for (size_t i = 0; i < list.ComputedLength(); ++i)
    {
      PropertyAccessor {list[i]}.Clear();
    }
  }

  template <auto propertyID, auto listMutableGetter, auto listGetter, typename ListType>
  void ApplyInheritCoordinatedValueListProperty(BuilderState &builderState) noexcept
  {
    using PropertyAccessor = CoordinatedValueListPropertyAccessor<propertyID>;
    using ConstPropertyAccessor = CoordinatedValueListPropertyConstAccessor<propertyID>;

    auto &list = (builderState.Style().*listMutableGetter)();
    auto &parentList = (builderState.ParentStyle().*listGetter)();

    size_t i = 0;
    size_t parentSize = parentList.IsInitial() ? 0 : parentList.ComputedLength();

    for (; i < parentSize && ConstPropertyAccessor {parentList[i]}.IsSet(); ++i)
    {
      if (list.ComputedLength() <= i)
      {
        list.Append(typename ListType::value_type {});
      }
      PropertyAccessor {list[i]}.Set(ForwardInheritedValue(ConstPropertyAccessor {parentList[i]}.Get()));
    }

    for (; i < list.ComputedLength(); ++i)
    {
      PropertyAccessor {list[i]}.Clear();
    }
  }

  template <auto propertyID, auto listMutableGetter, typename ItemType, typename ListType, typename Specified>
  void ApplyValueCoordinatedValueListProperty(BuilderState &builderState,
                                              const css::CommaSeparatedList<Specified> &value) noexcept
  {
    using PropertyAccessor = CoordinatedValueListPropertyAccessor<propertyID>;

    auto &list = (builderState.Style().*listMutableGetter)();

    size_t i = 0;
    for (const auto &item : value)
    {
      if (i >= list.ComputedLength())
      {
        list.Append(typename ListType::value_type {});
      }

      PropertyAccessor {list[i]}.Set(css::ConvertToComputed<ItemType>(item, builderState));
      ++i;
    }

    for (; i < list.ComputedLength(); ++i)
    {
      PropertyAccessor {list[i]}.Clear();
    }
  }

  // MARK: - Custom conversions

  inline void BuilderCustom::ApplyValueDirection(BuilderState &builderState,
                                                 const css::specified::DirectionKeyword &value) noexcept
  {
    builderState.Style().SetDirection(FromValueId<text::TextDirection>(css::SpecifiedKeyword(value)));
    builderState.Style().SetHasExplicitlySetDirection(true);
  }

  inline void BuilderCustom::ResetUsedZoom(BuilderState &builderState) noexcept
  {
    // Reset the zoom in effect. This allows the setZoom method to accurately compute a new zoom in effect.
    builderState.SetUsedZoom(builderState.ParentStyle().UsedZoom());
  }

  inline void BuilderCustom::ApplyInitialZoom(BuilderState &builderState) noexcept
  {
    ResetUsedZoom(builderState);
    builderState.SetZoom(style::ComputedStyle::InitialZoom());
  }

  inline void BuilderCustom::ApplyInheritZoom(BuilderState &builderState) noexcept
  {
    ResetUsedZoom(builderState);
    builderState.SetZoom(ForwardInheritedValue(builderState.ParentStyle().Zoom()));
  }

  inline void BuilderCustom::ApplyValueZoom(BuilderState &builderState,
                                            const css::specified::Zoom &value) noexcept
  {
    ResetUsedZoom(builderState);

    auto zoom = krys::SwitchOn(
      value, [&](const css::computed::Zoom::Number::CSS &number) -> css::computed::Zoom
      { return css::ConvertToComputed<css::computed::Zoom::Number>(number, builderState); },
      [&](const css::computed::Zoom::Percentage::CSS &percentage) -> css::computed::Zoom
      { return css::ConvertToComputed<css::computed::Zoom::Percentage>(percentage, builderState); });
    // FIXME: The spec says that zoom values of 0 should be treated as 1, not ignored entirely.
    // https://drafts.csswg.org/css-viewport/#valdef-zoom-number
    if (!zoom.IsZero())
    {
      builderState.SetZoom(zoom);
    }
  }

  inline void
    MaybeUpdateFontForLetterSpacingOrWordSpacing(BuilderState &builderState,
                                                 const css::ComputedStyleDependencies &dependencies) noexcept
  {
    // This is unfortunate. It's related to https://github.com/w3c/csswg-drafts/issues/5498.
    //
    // From StyleBuilder's point of view, there's a dependency cycle:
    // letter-spacing accepts an arbitrary <length>, which must be resolved against a font, which must
    // be selected after all the properties that affect font selection are processed, but letter-spacing
    // itself affects font selection because it can disable font features. StyleBuilder has some (valid)
    // krys_debug_assert()s which would fire because of this cycle.
    //
    // There isn't *actually* a dependency cycle, though, as none of the font-relative units are
    // actually sensitive to font features (luckily). The problem is that our StyleBuilder is only
    // smart enough to consider fonts as one indivisible thing, rather than having the deeper
    // understanding that different parts of fonts may or may not depend on each other.
    //
    // So, we update the font early here, so that if there is a font-relative unit inside the value,
    // its font is updated and ready to go. In the worst case there might be a second call to
    // updateFont() later, but that isn't bad for perf because 1. It only happens twice if there is
    // actually a font-relative unit passed to letter-spacing or word-spacing, and 2. updateFont() internally
    // has logic to only do work if the font is actually dirty.

    // Only font-relative units add properties.
    if (!dependencies.Properties.empty() || !dependencies.RootProperties.empty())
    {
      builderState.UpdateFont();
    }
  }

  inline void BuilderCustom::ApplyInheritWordSpacing(BuilderState &builderState) noexcept
  {
    builderState.Style().SetWordSpacing(
      ForwardInheritedValue(builderState.ParentStyle().ComputedWordSpacing()));
    builderState.SetFontDirty();
  }

  inline void BuilderCustom::ApplyInitialWordSpacing(BuilderState &builderState) noexcept
  {
    builderState.Style().SetWordSpacing(style::ComputedStyle::InitialWordSpacing());
    builderState.SetFontDirty();
  }

  inline void BuilderCustom::ApplyValueWordSpacing(BuilderState &builderState,
                                                   const css::specified::TextSpacing &value) noexcept
  {
    MaybeUpdateFontForLetterSpacingOrWordSpacing(builderState, css::CollectComputedStyleDependencies(value));
    builderState.Style().SetWordSpacing(
      css::ConvertToComputed<css::computed::WordSpacing>(value, builderState));
    builderState.SetFontDirty();
  }

  inline void BuilderCustom::ApplyInheritLetterSpacing(BuilderState &builderState) noexcept
  {
    builderState.Style().SetLetterSpacing(
      ForwardInheritedValue(builderState.ParentStyle().ComputedLetterSpacing()));
    builderState.SetFontDirty();
  }

  inline void BuilderCustom::ApplyInitialLetterSpacing(BuilderState &builderState) noexcept
  {
    builderState.Style().SetLetterSpacing(style::ComputedStyle::InitialLetterSpacing());
    builderState.SetFontDirty();
  }

  inline void BuilderCustom::ApplyValueLetterSpacing(BuilderState &builderState,
                                                     const css::specified::TextSpacing &value) noexcept
  {
    MaybeUpdateFontForLetterSpacingOrWordSpacing(builderState, css::CollectComputedStyleDependencies(value));
    builderState.Style().SetLetterSpacing(
      css::ConvertToComputed<css::computed::LetterSpacing>(value, builderState));
    builderState.SetFontDirty();
  }

  inline void BuilderCustom::ApplyInitialCaretColor(BuilderState &builderState) noexcept
  {
    builderState.Style().SetHasAutoCaretColor();
  }

  inline void BuilderCustom::ApplyInheritCaretColor(BuilderState &builderState) noexcept
  {
    auto &color = builderState.ParentStyle().CaretColor();
    if (builderState.ParentStyle().HasAutoCaretColor())
    {
      builderState.Style().SetHasAutoCaretColor();
    }
    else
    {
      builderState.Style().SetCaretColor(ForwardInheritedValue(color));
    }
  }

  inline void BuilderCustom::ApplyValueCaretColor(BuilderState &builderState,
                                                  const css::specified::ColorOrAuto &value) noexcept
  {
    if (const auto *color = std::get_if<css::specified::Color>(&value))
    {
      builderState.Style().SetCaretColor(css::ConvertToComputed<css::computed::Color>(*color, builderState));
    }
    else
    {
      builderState.Style().SetHasAutoCaretColor();
    }
  }

  inline void BuilderCustom::ApplyValueWritingMode(BuilderState &builderState,
                                                   const css::specified::WritingModeKeyword &value) noexcept
  {
    builderState.SetWritingMode(FromValueId<StyleWritingMode>(css::SpecifiedKeyword(value)));
    builderState.Style().SetHasExplicitlySetWritingMode(true);
  }

  inline void
    BuilderCustom::ApplyValueTextOrientation(BuilderState &builderState,
                                             const css::specified::TextOrientationKeyword &value) noexcept
  {
    builderState.SetTextOrientation(FromValueId<TextOrientation>(css::SpecifiedKeyword(value)));
  }

  inline void BuilderCustom::ApplyValueColorScheme(BuilderState &builderState,
                                                   const css::specified::ColorScheme &value) noexcept
  {
    builderState.Style().SetColorScheme(
      css::ConvertToComputed<css::computed::ColorScheme>(value, builderState));
    builderState.Style().SetHasExplicitlySetColorScheme(true);
  }

  inline void BuilderCustom::ApplyInitialFontFamily(BuilderState &builderState) noexcept
  {
    auto &fontDescription = builderState.GetFontDescription();
    auto initialDesc = FontCascadeDescription();

    // We need to adjust the size to account for the generic family change from monospace to non-monospace.
    if (fontDescription.UseFixedDefaultSize())
    {
      if (css::ValueId sizeIdentifier = fontDescription.KeywordSizeAsIdentifier();
          sizeIdentifier != css::ValueId::Invalid)
      {
        builderState.SetFontDescriptionFontSize(
          style::FontSizeForKeyword(static_cast<uint32>(sizeIdentifier), false, builderState.GetDocument()));
      }
    }

    if (!initialDesc.FirstFamily().View().empty())
    {
      builderState.SetFontDescriptionFamilies(css::computed::FontFamilies {
        List<CSSOMStringAtom> {initialDesc.Families}, fontDescription.IsSpecifiedFont});
    }
  }

  inline void BuilderCustom::ApplyInheritFontFamily(BuilderState &builderState) noexcept
  {
    builderState.SetFontDescriptionFamilies(ForwardInheritedValue(builderState.ParentStyle().FontFamily()));
  }

  inline void BuilderCustom::SetFontFamilies(BuilderState &builderState,
                                             css::computed::FontFamilies families) noexcept
  {
    auto &fontDescription = builderState.GetFontDescription();

    // Before mapping in a new font-family property, we should reset the generic family.
    bool oldFamilyUsedFixedDefaultSize = fontDescription.UseFixedDefaultSize();

    builderState.SetFontDescriptionFamilies(krys::move(families));

    if (fontDescription.UseFixedDefaultSize() != oldFamilyUsedFixedDefaultSize)
    {
      if (css::ValueId sizeIdentifier = fontDescription.KeywordSizeAsIdentifier();
          sizeIdentifier != css::ValueId::Invalid)
      {
        builderState.SetFontDescriptionFontSize(style::FontSizeForKeyword(
          static_cast<uint32>(sizeIdentifier), !oldFamilyUsedFixedDefaultSize, builderState.GetDocument()));
      }
    }
  }

  inline void BuilderCustom::ApplyValueFontFamily(BuilderState &builderState,
                                                  const css::specified::FontFamilies &value) noexcept
  {
    SetFontFamilies(builderState, css::ConvertToComputed<css::computed::FontFamilies>(value, builderState));
  }

  inline bool BuilderCustom::ApplySystemFont(css::PropertyId id, BuilderState &builderState,
                                             css::ValueId keyword) noexcept
  {
    krys_debug_assert(css::parse_property::IsSystemFontShorthand(keyword));
    const auto &font = builderState.GetDocument()
                         .GetSettings()
                         .Values.SystemFonts[css::parse_property::LowerFontShorthand(keyword)];
    switch (id)
    {
      case css::PropertyId::FontFamily:
        // The host's family for the keyword, or else the standard family.
        if (font.Family == null || font.Family.View().empty())
        {
          SetFontFamilies(builderState, {css::generic_font_family_names::StandardFamily(),
                                         css::computed::FontFamilyKind::Generic});
        }
        else
        {
          SetFontFamilies(builderState, {font.Family, css::computed::FontFamilyKind::Specified});
        }
        return true;
      case css::PropertyId::FontSize:
        builderState.SetFontDescriptionKeywordSizeFromIdentifier(css::ValueId::Invalid);
        builderState.SetFontDescriptionIsAbsoluteSize(true);
        if (font.Size >= 0)
        {
          builderState.SetFontDescriptionFontSize(
            std::min(MaximumAllowedFontSize, static_cast<float>(font.Size)));
        }
        return true;
      case css::PropertyId::FontWeight: builderState.SetFontDescriptionWeight(font.Weight); return true;
      default:                          return false;
    }
  }

  inline void BuilderCustom::ApplyInitialBorderTopWidth(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderTopWidth(
      css::computed::LineWidth {style::ComputedStyle::InitialBorderTopWidth().Value.UnresolvedValue()
                                * builderState.Style().UsedZoom()});
  }

  inline void BuilderCustom::ApplyInitialBorderRightWidth(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderRightWidth(
      css::computed::LineWidth {style::ComputedStyle::InitialBorderRightWidth().Value.UnresolvedValue()
                                * builderState.Style().UsedZoom()});
  }

  inline void BuilderCustom::ApplyInitialBorderBottomWidth(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderBottomWidth(
      css::computed::LineWidth {style::ComputedStyle::InitialBorderBottomWidth().Value.UnresolvedValue()
                                * builderState.Style().UsedZoom()});
  }

  inline void BuilderCustom::ApplyInitialBorderLeftWidth(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderLeftWidth(
      css::computed::LineWidth {style::ComputedStyle::InitialBorderLeftWidth().Value.UnresolvedValue()
                                * builderState.Style().UsedZoom()});
  }

  inline void BuilderCustom::ApplyInitialOutlineWidth(BuilderState &builderState) noexcept
  {
    builderState.Style().SetOutlineWidth(css::computed::LineWidth {
      style::ComputedStyle::InitialOutlineWidth().Value.UnresolvedValue() * builderState.Style().UsedZoom()});
  }

  inline void BuilderCustom::ApplyInitialColumnRuleWidth(BuilderState &builderState) noexcept
  {
    builderState.Style().SetColumnRuleWidth(
      css::computed::LineWidth {style::ComputedStyle::InitialColumnRuleWidth().Value.UnresolvedValue()
                                * builderState.Style().UsedZoom()});
  }

  inline void BuilderCustom::ApplyInitialBorderBottomLeftRadius(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderBottomLeftRadius(style::ComputedStyle::InitialBorderBottomLeftRadius());
    builderState.Style().SetHasExplicitlySetBorderBottomLeftRadius(false);
  }

  inline void BuilderCustom::ApplyInheritBorderBottomLeftRadius(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderBottomLeftRadius(
      ForwardInheritedValue(builderState.ParentStyle().BorderBottomLeftRadius()));
    builderState.Style().SetHasExplicitlySetBorderBottomLeftRadius(
      builderState.ParentStyle().HasExplicitlySetBorderBottomLeftRadius());
  }

  inline void BuilderCustom::ApplyValueBorderBottomLeftRadius(
    BuilderState &builderState, const css::specified::BorderRadius::Corner &value) noexcept
  {
    builderState.Style().SetBorderBottomLeftRadius(
      css::ConvertToComputed<css::computed::BorderRadiusValue>(value, builderState));
    builderState.Style().SetHasExplicitlySetBorderBottomLeftRadius(true);
  }

  inline void BuilderCustom::ApplyInitialBorderBottomRightRadius(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderBottomRightRadius(style::ComputedStyle::InitialBorderBottomRightRadius());
    builderState.Style().SetHasExplicitlySetBorderBottomRightRadius(false);
  }

  inline void BuilderCustom::ApplyInheritBorderBottomRightRadius(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderBottomRightRadius(
      ForwardInheritedValue(builderState.ParentStyle().BorderBottomRightRadius()));
    builderState.Style().SetHasExplicitlySetBorderBottomRightRadius(
      builderState.ParentStyle().HasExplicitlySetBorderBottomRightRadius());
  }

  inline void BuilderCustom::ApplyValueBorderBottomRightRadius(
    BuilderState &builderState, const css::specified::BorderRadius::Corner &value) noexcept
  {
    builderState.Style().SetBorderBottomRightRadius(
      css::ConvertToComputed<css::computed::BorderRadiusValue>(value, builderState));
    builderState.Style().SetHasExplicitlySetBorderBottomRightRadius(true);
  }

  inline void BuilderCustom::ApplyInitialBorderTopLeftRadius(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderTopLeftRadius(style::ComputedStyle::InitialBorderTopLeftRadius());
    builderState.Style().SetHasExplicitlySetBorderTopLeftRadius(false);
  }

  inline void BuilderCustom::ApplyInheritBorderTopLeftRadius(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderTopLeftRadius(
      ForwardInheritedValue(builderState.ParentStyle().BorderTopLeftRadius()));
    builderState.Style().SetHasExplicitlySetBorderTopLeftRadius(
      builderState.ParentStyle().HasExplicitlySetBorderTopLeftRadius());
  }

  inline void
    BuilderCustom::ApplyValueBorderTopLeftRadius(BuilderState &builderState,
                                                 const css::specified::BorderRadius::Corner &value) noexcept
  {
    builderState.Style().SetBorderTopLeftRadius(
      css::ConvertToComputed<css::computed::BorderRadiusValue>(value, builderState));
    builderState.Style().SetHasExplicitlySetBorderTopLeftRadius(true);
  }

  inline void BuilderCustom::ApplyInitialBorderTopRightRadius(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderTopRightRadius(style::ComputedStyle::InitialBorderTopRightRadius());
    builderState.Style().SetHasExplicitlySetBorderTopRightRadius(false);
  }

  inline void BuilderCustom::ApplyInheritBorderTopRightRadius(BuilderState &builderState) noexcept
  {
    builderState.Style().SetBorderTopRightRadius(
      ForwardInheritedValue(builderState.ParentStyle().BorderTopRightRadius()));
    builderState.Style().SetHasExplicitlySetBorderTopRightRadius(
      builderState.ParentStyle().HasExplicitlySetBorderTopRightRadius());
  }

  inline void
    BuilderCustom::ApplyValueBorderTopRightRadius(BuilderState &builderState,
                                                  const css::specified::BorderRadius::Corner &value) noexcept
  {
    builderState.Style().SetBorderTopRightRadius(
      css::ConvertToComputed<css::computed::BorderRadiusValue>(value, builderState));
    builderState.Style().SetHasExplicitlySetBorderTopRightRadius(true);
  }

  inline void BuilderCustom::ApplyInitialCounter(BuilderState &builderState, CounterList list) noexcept
  {
    if (!(builderState.Style().GetCounterDirectives().*list).empty())
    {
      (builderState.Style().AccessCounterDirectives().*list).clear();
    }
  }

  inline void BuilderCustom::ApplyInheritCounter(BuilderState &builderState, CounterList list) noexcept
  {
    builderState.Style().AccessCounterDirectives().*list =
      builderState.ParentStyle().GetCounterDirectives().*list;
  }

  inline void BuilderCustom::ApplyValueCounter(BuilderState &builderState, CounterList list,
                                               const css::specified::CounterDirectives &value) noexcept
  {
    const auto *specified =
      std::get_if<css::SpaceSeparatedList<css::specified::CounterDirective>>(&value.Value);
    if (!specified)
    {
      ApplyInitialCounter(builderState, list);
      return;
    }

    List<CounterDirective> directives;
    for (const auto &directive : specified->Value)
    {
      const auto &name = directive.Name.Value;
      auto counterValue = static_cast<int32>(css::ConvertToComputed(directive.Value, builderState).Value);
      auto existing = std::ranges::find(directives, name, &CounterDirective::Name);
      if (existing == directives.end())
      {
        directives.push_back({.Name = name, .Value = counterValue});
      }
      else if (list == &CounterDirectiveLists::Increment)
      {
        existing->Value = SaturatedSum(existing->Value, counterValue);
      }
      else
      {
        // https://drafts.csswg.org/css-lists-3/#propdef-counter-reset
        // Only the last value of a counter is used.
        existing->Value = counterValue;
      }
    }
    builderState.Style().AccessCounterDirectives().*list = krys::move(directives);
  }

  inline void BuilderCustom::ApplyInitialCounterIncrement(BuilderState &builderState) noexcept
  {
    ApplyInitialCounter(builderState, &CounterDirectiveLists::Increment);
  }

  inline void BuilderCustom::ApplyInheritCounterIncrement(BuilderState &builderState) noexcept
  {
    ApplyInheritCounter(builderState, &CounterDirectiveLists::Increment);
  }

  inline void
    BuilderCustom::ApplyValueCounterIncrement(BuilderState &builderState,
                                              const css::specified::CounterDirectives &value) noexcept
  {
    ApplyValueCounter(builderState, &CounterDirectiveLists::Increment, value);
  }

  inline void BuilderCustom::ApplyInitialCounterReset(BuilderState &builderState) noexcept
  {
    ApplyInitialCounter(builderState, &CounterDirectiveLists::Reset);
  }

  inline void BuilderCustom::ApplyInheritCounterReset(BuilderState &builderState) noexcept
  {
    ApplyInheritCounter(builderState, &CounterDirectiveLists::Reset);
  }

  inline void BuilderCustom::ApplyValueCounterReset(BuilderState &builderState,
                                                    const css::specified::CounterDirectives &value) noexcept
  {
    ApplyValueCounter(builderState, &CounterDirectiveLists::Reset, value);
  }

  inline void BuilderCustom::ApplyInitialCounterSet(BuilderState &builderState) noexcept
  {
    ApplyInitialCounter(builderState, &CounterDirectiveLists::Set);
  }

  inline void BuilderCustom::ApplyInheritCounterSet(BuilderState &builderState) noexcept
  {
    ApplyInheritCounter(builderState, &CounterDirectiveLists::Set);
  }

  inline void BuilderCustom::ApplyValueCounterSet(BuilderState &builderState,
                                                  const css::specified::CounterDirectives &value) noexcept
  {
    ApplyValueCounter(builderState, &CounterDirectiveLists::Set, value);
  }

  inline void BuilderCustom::ApplyInitialFill(BuilderState &builderState) noexcept
  {
    auto &style = builderState.Style();
    style.SetFill(style::ComputedStyle::InitialFill());
  }

  inline void BuilderCustom::ApplyInheritFill(BuilderState &builderState) noexcept
  {
    auto &style = builderState.Style();
    auto &parentStyle = builderState.ParentStyle();

    style.SetFill(ForwardInheritedValue(parentStyle.Fill()));
  }

  inline void BuilderCustom::ApplyValueFill(BuilderState &builderState,
                                            const css::specified::SVGPaint &value) noexcept
  {
    auto &style = builderState.Style();
    style.SetFill(css::ConvertToComputed<css::computed::SVGPaint>(value, builderState));
  }

  inline void BuilderCustom::ApplyInitialStroke(BuilderState &builderState) noexcept
  {
    auto &style = builderState.Style();
    style.SetStroke(style::ComputedStyle::InitialStroke());
  }

  inline void BuilderCustom::ApplyInheritStroke(BuilderState &builderState) noexcept
  {
    auto &style = builderState.Style();
    auto &parentStyle = builderState.ParentStyle();

    style.SetStroke(ForwardInheritedValue(parentStyle.Stroke()));
  }

  inline void BuilderCustom::ApplyValueStroke(BuilderState &builderState,
                                              const css::specified::SVGPaint &value) noexcept
  {
    auto &style = builderState.Style();
    style.SetStroke(css::ConvertToComputed<css::computed::SVGPaint>(value, builderState));
  }

  inline void BuilderCustom::ApplyInitialFontSize(BuilderState &builderState) noexcept
  {
    auto fontDescription = builderState.GetFontDescription();
    float size = style::FontSizeForKeyword(static_cast<uint32>(css::ValueId::Medium),
                                           fontDescription.UseFixedDefaultSize(), builderState.GetDocument());

    if (size < 0)
    {
      return;
    }

    fontDescription.SetKeywordSizeFromIdentifier(css::ValueId::Medium);
    builderState.SetFontSize(fontDescription, size);
    builderState.SetFontDescription(krys::move(fontDescription));
  }

  inline void BuilderCustom::ApplyInheritFontSize(BuilderState &builderState) noexcept
  {
    const auto &parentFontDescription = builderState.ParentStyle().GetFontDescription();
    float size = parentFontDescription.SpecifiedSize;

    if (size < 0)
    {
      return;
    }

    builderState.SetFontDescriptionKeywordSize(parentFontDescription.KeywordSize);
    builderState.SetFontDescriptionFontSize(size);
  }

  // When the CSS keyword "larger" is used, this function will attempt to match within the keyword
  // table, and failing that, will simply multiply by 1.2.
  inline float BuilderCustom::LargerFontSize(float size) noexcept
  {
    // FIXME: Figure out where we fall in the size ranges (xx-small to xxx-large) and scale up to
    // the next size level.
    return size * 1.2f;
  }

  // Like the previous function, but for the keyword "smaller".
  inline float BuilderCustom::SmallerFontSize(float size) noexcept
  {
    // FIXME: Figure out where we fall in the size ranges (xx-small to xxx-large) and scale down to
    // the next size level.
    return size / 1.2f;
  }

  inline float BuilderCustom::DetermineRubyTextSizeMultiplier(BuilderState &builderState) noexcept
  {
    if (!builderState.Style().IsInterCharacterRubyPosition())
    {
      return 0.5f;
    }

    auto rubyPosition = builderState.Style().RubyPosition();
    if (rubyPosition == css::computed::RubyPosition::InterCharacter)
    {
      // If the writing mode of the enclosing ruby container is vertical, 'inter-character' value has the same
      // effect as over.
      return !builderState.ParentStyle().GetWritingMode().IsVerticalTypographic() ? 0.3f : 0.5f;
    }

    // Legacy inter-character behavior.
    // FIXME: This hack is to ensure tone marks are the same size as
    // the bopomofo. This code will go away if we make a special renderer
    // for the tone marks eventually.
    for (auto *ancestor = builderState.GetElement() ? builderState.GetElement()->ParentElement() : nullptr;
         ancestor; ancestor = ancestor->ParentElement())
    {
      if (Is<HTMLElement>(*ancestor) && ancestor->TagQualifiedName().TagName() == TagName::rt)
      {
        return 1.0f;
      }
    }
    return 0.25f;
  }

  // https://w3c.github.io/mathml-core/#the-math-script-level-property
  inline float BuilderCustom::DetermineMathDepthScale(BuilderState &builderState) noexcept
  {
    // Step 1.
    auto inherited = builderState.ParentStyle().MathDepth();
    auto computed = builderState.Style().MathDepth();
    float scale = 1.0f;
    float scaleDown = 0.71f;

    // Step 2.
    if (inherited == computed)
    {
      return scale;
    }
    bool invertScaleFactor = false;
    if (computed < inherited)
    {
      std::swap(computed, inherited);
      invertScaleFactor = true;
    }

    // Step 3.
    int exponent = computed.Value - inherited.Value;

    // Step 4.

    // Step 5.
    scale *= static_cast<float>(std::pow(scaleDown, exponent));

    // Step 6.
    return invertScaleFactor ? 1.f / scale : scale;
  }

  /// @brief Whether @p size, a `font-size`, depends on the parent's font: a percentage, or in its units.
  KRYS_NODISCARD inline bool
    IsRelativeToParentFontSize(const css::specified::LengthPercentage<css::NonNegative> &size) noexcept
  {
    if (auto raw = size.GetRaw())
    {
      return css::SwitchOnUnitType(
        raw->Unit, [](css::PercentageUnit) { return true; },
        [](css::LengthUnit unit)
        {
          return css::IsFontRelativeLength(css::ToUnitType(unit))
                 && !css::IsRootFontRelativeLength(css::ToUnitType(unit));
        });
    }
    return size.GetCalc()->Calc().GetCategory() != css::Category::Length
           || !css::CollectComputedStyleDependencies(size).Properties.empty();
  }

  inline void BuilderCustom::ApplyValueFontSize(BuilderState &builderState,
                                                const css::specified::FontSize &value) noexcept
  {
    auto &fontDescription = builderState.GetFontDescription();
    builderState.SetFontDescriptionKeywordSizeFromIdentifier(css::ValueId::Invalid);

    float parentSize = builderState.ParentStyle().GetFontDescription().SpecifiedSize;
    bool parentIsAbsoluteSize = builderState.ParentStyle().GetFontDescription().IsAbsoluteSize;

    float size = 0;
    if (css::ValueId ident = css::SpecifiedKeyword(value); ident != css::ValueId::Invalid)
    {
      builderState.SetFontDescriptionIsAbsoluteSize(
        parentIsAbsoluteSize
        && (ident == css::ValueId::Larger || ident == css::ValueId::Smaller
            || ident == css::ValueId::InternalRubyText || ident == css::ValueId::Math));

      switch (ident)
      {
        case css::ValueId::XxSmall:
        case css::ValueId::XSmall:
        case css::ValueId::Small:
        case css::ValueId::Medium:
        case css::ValueId::Large:
        case css::ValueId::XLarge:
        case css::ValueId::XxLarge:
        case css::ValueId::XxxLarge:
          size = style::FontSizeForKeyword(static_cast<uint32>(ident), fontDescription.UseFixedDefaultSize(),
                                           builderState.GetDocument());
          builderState.SetFontDescriptionKeywordSizeFromIdentifier(ident);
          break;
        case css::ValueId::Larger:  size = LargerFontSize(parentSize); break;
        case css::ValueId::Smaller: size = SmallerFontSize(parentSize); break;
        case css::ValueId::Math:    size = DetermineMathDepthScale(builderState) * parentSize; break;
        case css::ValueId::InternalRubyText:
          size = DetermineRubyTextSizeMultiplier(builderState) * parentSize;
          break;
        default: break;
      }
    }
    else
    {
      auto length = *value.TryGet<css::specified::LengthPercentage<css::NonNegative>>();
      builderState.SetFontDescriptionIsAbsoluteSize(parentIsAbsoluteSize
                                                    || !IsRelativeToParentFontSize(length));
      size = Evaluate<float>(
        css::ConvertToComputed(length, builderState.CssToLengthConversionData().CopyForFontSize()),
        parentSize, style::ZoomNeeded {});
    }

    if (size < 0)
    {
      return;
    }

    builderState.SetFontDescriptionFontSize(std::min(MaximumAllowedFontSize, size));
  }

  inline void BuilderCustom::ApplyValueStrokeWidth(BuilderState &builderState,
                                                   const css::specified::StrokeWidth &value) noexcept
  {
    builderState.Style().SetStrokeWidth(
      css::ConvertToComputed<css::computed::StrokeWidth>(value, builderState));
    builderState.Style().SetHasExplicitlySetStrokeWidth(true);
  }

  inline void BuilderCustom::ApplyValueStrokeColor(BuilderState &builderState,
                                                   const css::specified::Color &value) noexcept
  {
    builderState.Style().SetStrokeColor(css::ConvertToComputed<css::computed::Color>(value, builderState));
    builderState.Style().SetHasExplicitlySetStrokeColor(true);
  }

  // For the color property, "currentcolor" is actually the inherited computed color.
  inline void BuilderCustom::ApplyValueColor(BuilderState &builderState,
                                             const css::specified::Color &value) noexcept
  {
    auto color = css::ConvertToComputed<css::computed::Color>(value, builderState);
    builderState.Style().SetColor(color.ResolveColor(builderState.ParentStyle().Color()));

    builderState.Style().SetDisallowsFastPathInheritance();
    builderState.Style().SetHasExplicitlySetColor(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInitialColor(BuilderState &builderState) noexcept
  {
    builderState.Style().SetColor(style::ComputedStyle::InitialColor());

    builderState.Style().SetDisallowsFastPathInheritance();
    builderState.Style().SetHasExplicitlySetColor(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInheritColor(BuilderState &builderState) noexcept
  {
    builderState.Style().SetColor(ForwardInheritedValue(builderState.ParentStyle().Color()));

    builderState.Style().SetDisallowsFastPathInheritance();
    builderState.Style().SetHasExplicitlySetColor(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInitialPaddingBottom(BuilderState &builderState) noexcept
  {
    builderState.Style().SetPaddingBottom(style::ComputedStyle::InitialPaddingBottom());
    builderState.Style().SetHasExplicitlySetPaddingBottom(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInheritPaddingBottom(BuilderState &builderState) noexcept
  {
    builderState.Style().SetPaddingBottom(ForwardInheritedValue(builderState.ParentStyle().PaddingBottom()));
    builderState.Style().SetHasExplicitlySetPaddingBottom(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyValuePaddingBottom(
    BuilderState &builderState,
    const css::specified::LengthPercentage<css::NonNegativeUnzoomed> &value) noexcept
  {
    builderState.Style().SetPaddingBottom(
      css::ConvertToComputed<css::computed::PaddingEdge>(value, builderState));
    builderState.Style().SetHasExplicitlySetPaddingBottom(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInitialPaddingLeft(BuilderState &builderState) noexcept
  {
    builderState.Style().SetPaddingLeft(style::ComputedStyle::InitialPaddingLeft());
    builderState.Style().SetHasExplicitlySetPaddingLeft(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInheritPaddingLeft(BuilderState &builderState) noexcept
  {
    builderState.Style().SetPaddingLeft(ForwardInheritedValue(builderState.ParentStyle().PaddingLeft()));
    builderState.Style().SetHasExplicitlySetPaddingLeft(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyValuePaddingLeft(
    BuilderState &builderState,
    const css::specified::LengthPercentage<css::NonNegativeUnzoomed> &value) noexcept
  {
    builderState.Style().SetPaddingLeft(
      css::ConvertToComputed<css::computed::PaddingEdge>(value, builderState));
    builderState.Style().SetHasExplicitlySetPaddingLeft(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInitialPaddingRight(BuilderState &builderState) noexcept
  {
    builderState.Style().SetPaddingRight(style::ComputedStyle::InitialPaddingRight());
    builderState.Style().SetHasExplicitlySetPaddingRight(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInheritPaddingRight(BuilderState &builderState) noexcept
  {
    builderState.Style().SetPaddingRight(ForwardInheritedValue(builderState.ParentStyle().PaddingRight()));
    builderState.Style().SetHasExplicitlySetPaddingRight(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyValuePaddingRight(
    BuilderState &builderState,
    const css::specified::LengthPercentage<css::NonNegativeUnzoomed> &value) noexcept
  {
    builderState.Style().SetPaddingRight(
      css::ConvertToComputed<css::computed::PaddingEdge>(value, builderState));
    builderState.Style().SetHasExplicitlySetPaddingRight(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInitialPaddingTop(BuilderState &builderState) noexcept
  {
    builderState.Style().SetPaddingTop(style::ComputedStyle::InitialPaddingTop());
    builderState.Style().SetHasExplicitlySetPaddingTop(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyInheritPaddingTop(BuilderState &builderState) noexcept
  {
    builderState.Style().SetPaddingTop(ForwardInheritedValue(builderState.ParentStyle().PaddingTop()));
    builderState.Style().SetHasExplicitlySetPaddingTop(builderState.IsAuthorOrigin());
  }

  inline void BuilderCustom::ApplyValuePaddingTop(
    BuilderState &builderState,
    const css::specified::LengthPercentage<css::NonNegativeUnzoomed> &value) noexcept
  {
    builderState.Style().SetPaddingTop(
      css::ConvertToComputed<css::computed::PaddingEdge>(value, builderState));
    builderState.Style().SetHasExplicitlySetPaddingTop(builderState.IsAuthorOrigin());
  }

#undef KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS
}
