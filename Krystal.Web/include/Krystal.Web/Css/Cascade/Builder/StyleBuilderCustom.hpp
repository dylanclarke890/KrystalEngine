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

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderStateInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/Css/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterDirectives.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterIncrement.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterReset.hpp"
#include "Krystal.Web/Css/Lists/Specified/CounterSet.hpp"
#include "Krystal.Web/Css/Properties/PropertySpecified.hpp"
#include "Krystal.Web/Css/Values/Computed/CoordinatedValueListValue.hpp"
#include "Krystal.Web/Css/Values/Computed/LengthPercentageConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberEvaluation.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Traits/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/Css/Viewport/Specified/Zoom.hpp"
#include "Krystal.Web/Css/WritingModes/Specified/Direction.hpp"
#include "Krystal.Web/Css/WritingModes/Specified/TextOrientation.hpp"
#include "Krystal.Web/Css/WritingModes/Specified/WritingMode.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/Style/CounterDirectives.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::css
{
#define KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(property)                                                      \
  static void ApplyInherit##property(StyleBuilderState &) noexcept;                                          \
  static void ApplyInitial##property(StyleBuilderState &) noexcept;                                          \
  static void ApplyValue##property(StyleBuilderState &,                                                      \
                                   const css::PropertySpecified<css::PropertyId::property> &) noexcept

  /// @brief The initial @p width, such as `medium`, in an element's zoomed pixels.
  KRYS_NODISCARD inline computed::LineWidth ZoomedLineWidth(const computed::LineWidth &width,
                                                            StyleBuilderState &builderState) noexcept
  {
    return computed::LineWidth {width.Value.UnresolvedValue() * builderState.Style().UsedZoom()};
  }

  // Note that we assume the CSS parser only allows valid values.
  class StyleBuilderCustom
  {
  public:
    // Custom handling of inherit, initial and value setting.
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(Color);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(CounterIncrement);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(CounterReset);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(CounterSet);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(FontFamily);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(FontSize);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(LetterSpacing);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(WordSpacing);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(Zoom);

    // Custom handling of value setting only.
    static void ApplyValueDirection(StyleBuilderState &, const specified::Direction &) noexcept;

    static void ApplyValueTextOrientation(StyleBuilderState &, const specified::TextOrientation &) noexcept;

    static void ApplyValueWritingMode(StyleBuilderState &, const specified::WritingMode &) noexcept;

    /// @brief Applies what the system font @p keyword, set by a `font` shorthand such as `font: caption`,
    /// sets the longhand @p id to; returns false for the longhands it leaves at their initial value.
    KRYS_NODISCARD static bool ApplySystemFont(PropertyId id, StyleBuilderState &, ValueId keyword) noexcept;

  private:
    static void ResetUsedZoom(StyleBuilderState &) noexcept;

    static void SetFontFamilies(StyleBuilderState &, computed::FontFamily) noexcept;

    using CounterList = List<CounterDirective> CounterDirectiveLists::*;

    static void ApplyInitialCounter(StyleBuilderState &, CounterList) noexcept;

    static void ApplyInheritCounter(StyleBuilderState &, CounterList) noexcept;

    static void ApplyValueCounter(StyleBuilderState &, CounterList,
                                  const specified::CounterDirectives &) noexcept;

    KRYS_NODISCARD static float LargerFontSize(float size) noexcept;

    KRYS_NODISCARD static float SmallerFontSize(float size) noexcept;

    KRYS_NODISCARD static float DetermineRubyTextSizeMultiplier(StyleBuilderState &) noexcept;

    KRYS_NODISCARD static float DetermineMathDepthScale(StyleBuilderState &) noexcept;
  };

  // MARK: - CoordinatedValueList Utilities

  template <auto propertyID, auto listMutableGetter, typename ListType>
  void ApplyInitialCoordinatedValueListProperty(StyleBuilderState &builderState) noexcept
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
  void ApplyInheritCoordinatedValueListProperty(StyleBuilderState &builderState) noexcept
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
      PropertyAccessor {list[i]}.Set(ConstPropertyAccessor {parentList[i]}.Get());
    }

    for (; i < list.ComputedLength(); ++i)
    {
      PropertyAccessor {list[i]}.Clear();
    }
  }

  template <auto propertyID, auto listMutableGetter, typename ItemType, typename ListType, typename Specified>
  void ApplyValueCoordinatedValueListProperty(StyleBuilderState &builderState,
                                              const CommaSeparated<SmallList<Specified, 0>> &value) noexcept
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

      PropertyAccessor {list[i]}.Set(ToComputed<ItemType>(item, builderState));
      ++i;
    }

    for (; i < list.ComputedLength(); ++i)
    {
      PropertyAccessor {list[i]}.Clear();
    }
  }

  // MARK: - Custom conversions

  inline void StyleBuilderCustom::ApplyValueDirection(StyleBuilderState &builderState,
                                                      const specified::Direction &value) noexcept
  {
    builderState.Style().SetDirection(ToComputed<text::TextDirection>(value));
    builderState.Style().SetHasExplicitlySetDirection(true);
  }

  inline void StyleBuilderCustom::ResetUsedZoom(StyleBuilderState &builderState) noexcept
  {
    // Reset the zoom in effect. This allows the setZoom method to accurately compute a new zoom in effect.
    builderState.SetUsedZoom(builderState.ParentStyle().UsedZoom());
  }

  inline void StyleBuilderCustom::ApplyInitialZoom(StyleBuilderState &builderState) noexcept
  {
    ResetUsedZoom(builderState);
    builderState.SetZoom(ComputedStyle::InitialZoom());
  }

  inline void StyleBuilderCustom::ApplyInheritZoom(StyleBuilderState &builderState) noexcept
  {
    ResetUsedZoom(builderState);
    builderState.SetZoom(builderState.ParentStyle().Zoom());
  }

  inline void StyleBuilderCustom::ApplyValueZoom(StyleBuilderState &builderState,
                                                 const specified::Zoom &value) noexcept
  {
    ResetUsedZoom(builderState);

    auto zoom = krys::SwitchOn(
      value, [&](const computed::Zoom::Number::CSS &number) -> computed::Zoom
      { return ToComputed<computed::Zoom::Number>(number, builderState); },
      [&](const computed::Zoom::Percentage::CSS &percentage) -> computed::Zoom
      { return ToComputed<computed::Zoom::Percentage>(percentage, builderState); });
    // FIXME: The spec says that zoom values of 0 should be treated as 1, not ignored entirely.
    // https://drafts.csswg.org/css-viewport/#valdef-zoom-number
    if (!zoom.IsZero())
    {
      builderState.SetZoom(zoom);
    }
  }

  inline void
    MaybeUpdateFontForLetterSpacingOrWordSpacing(StyleBuilderState &builderState,
                                                 const ComputedStyleDependencies &dependencies) noexcept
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

  inline void StyleBuilderCustom::ApplyInheritWordSpacing(StyleBuilderState &builderState) noexcept
  {
    builderState.Style().SetWordSpacing(builderState.ParentStyle().ComputedWordSpacing());
    builderState.SetFontDirty();
  }

  inline void StyleBuilderCustom::ApplyInitialWordSpacing(StyleBuilderState &builderState) noexcept
  {
    builderState.Style().SetWordSpacing(ComputedStyle::InitialWordSpacing());
    builderState.SetFontDirty();
  }

  inline void StyleBuilderCustom::ApplyValueWordSpacing(StyleBuilderState &builderState,
                                                        const specified::TextSpacing &value) noexcept
  {
    MaybeUpdateFontForLetterSpacingOrWordSpacing(builderState, CollectDependencies(value));
    builderState.Style().SetWordSpacing(ToComputed<computed::WordSpacing>(value, builderState));
    builderState.SetFontDirty();
  }

  inline void StyleBuilderCustom::ApplyInheritLetterSpacing(StyleBuilderState &builderState) noexcept
  {
    builderState.Style().SetLetterSpacing(builderState.ParentStyle().ComputedLetterSpacing());
    builderState.SetFontDirty();
  }

  inline void StyleBuilderCustom::ApplyInitialLetterSpacing(StyleBuilderState &builderState) noexcept
  {
    builderState.Style().SetLetterSpacing(ComputedStyle::InitialLetterSpacing());
    builderState.SetFontDirty();
  }

  inline void StyleBuilderCustom::ApplyValueLetterSpacing(StyleBuilderState &builderState,
                                                          const specified::TextSpacing &value) noexcept
  {
    MaybeUpdateFontForLetterSpacingOrWordSpacing(builderState, CollectDependencies(value));
    builderState.Style().SetLetterSpacing(ToComputed<computed::LetterSpacing>(value, builderState));
    builderState.SetFontDirty();
  }

  inline void StyleBuilderCustom::ApplyValueWritingMode(StyleBuilderState &builderState,
                                                        const specified::WritingMode &value) noexcept
  {
    builderState.SetWritingMode(ToComputed<StyleWritingMode>(value));
    builderState.Style().SetHasExplicitlySetWritingMode(true);
  }

  inline void StyleBuilderCustom::ApplyValueTextOrientation(StyleBuilderState &builderState,
                                                            const specified::TextOrientation &value) noexcept
  {
    builderState.SetTextOrientation(ToComputed<TextOrientation>(value));
  }

  inline void StyleBuilderCustom::ApplyInitialFontFamily(StyleBuilderState &builderState) noexcept
  {
    auto &fontDescription = builderState.GetFontDescription();
    auto initialDesc = FontCascadeDescription();

    // We need to adjust the size to account for the generic family change from monospace to non-monospace.
    if (fontDescription.UseFixedDefaultSize())
    {
      if (ValueId sizeIdentifier = fontDescription.KeywordSizeAsIdentifier();
          sizeIdentifier != ValueId::Invalid)
      {
        builderState.SetFontDescriptionFontSize(
          css::FontSizeForKeyword(static_cast<uint32>(sizeIdentifier), false, builderState.GetDocument()));
      }
    }

    if (!initialDesc.FirstFamily().View().empty())
    {
      builderState.SetFontDescriptionFamilies(
        computed::FontFamily {List<CSSOMStringAtom> {initialDesc.Families}, fontDescription.IsSpecifiedFont});
    }
  }

  inline void StyleBuilderCustom::ApplyInheritFontFamily(StyleBuilderState &builderState) noexcept
  {
    builderState.SetFontDescriptionFamilies(builderState.ParentStyle().FontFamily());
  }

  inline void StyleBuilderCustom::SetFontFamilies(StyleBuilderState &builderState,
                                                  computed::FontFamily families) noexcept
  {
    auto &fontDescription = builderState.GetFontDescription();

    // Before mapping in a new font-family property, we should reset the generic family.
    bool oldFamilyUsedFixedDefaultSize = fontDescription.UseFixedDefaultSize();

    builderState.SetFontDescriptionFamilies(krys::move(families));

    if (fontDescription.UseFixedDefaultSize() != oldFamilyUsedFixedDefaultSize)
    {
      if (ValueId sizeIdentifier = fontDescription.KeywordSizeAsIdentifier();
          sizeIdentifier != ValueId::Invalid)
      {
        builderState.SetFontDescriptionFontSize(css::FontSizeForKeyword(
          static_cast<uint32>(sizeIdentifier), !oldFamilyUsedFixedDefaultSize, builderState.GetDocument()));
      }
    }
  }

  inline void StyleBuilderCustom::ApplyValueFontFamily(StyleBuilderState &builderState,
                                                       const specified::FontFamily &value) noexcept
  {
    SetFontFamilies(builderState, ToComputed<computed::FontFamily>(value, builderState));
  }

  inline bool StyleBuilderCustom::ApplySystemFont(PropertyId id, StyleBuilderState &builderState,
                                                  ValueId keyword) noexcept
  {
    krys_debug_assert(parse_property::IsSystemFontShorthand(keyword));
    const auto &font = builderState.GetDocument()
                         .GetSettings()
                         .Values.SystemFonts[parse_property::LowerFontShorthand(keyword)];
    switch (id)
    {
      case PropertyId::FontFamily:
        // The host's family for the keyword, or else the standard family.
        if (font.Family == null || font.Family.View().empty())
        {
          SetFontFamilies(builderState,
                          {generic_font_family_names::StandardFamily(), computed::FontFamilyKind::Generic});
        }
        else
        {
          SetFontFamilies(builderState, {font.Family, computed::FontFamilyKind::Specified});
        }
        return true;
      case PropertyId::FontSize:
        builderState.SetFontDescriptionKeywordSizeFromIdentifier(ValueId::Invalid);
        builderState.SetFontDescriptionIsAbsoluteSize(true);
        if (font.Size >= 0)
        {
          builderState.SetFontDescriptionFontSize(
            std::min(MaximumAllowedFontSize, static_cast<float>(font.Size)));
        }
        return true;
      case PropertyId::FontWeight: builderState.SetFontDescriptionWeight(font.Weight); return true;
      default:                     return false;
    }
  }

  inline void StyleBuilderCustom::ApplyInitialCounter(StyleBuilderState &builderState,
                                                      CounterList list) noexcept
  {
    if (!(builderState.Style().GetCounterDirectives().*list).empty())
    {
      (builderState.Style().AccessCounterDirectives().*list).clear();
    }
  }

  inline void StyleBuilderCustom::ApplyInheritCounter(StyleBuilderState &builderState,
                                                      CounterList list) noexcept
  {
    builderState.Style().AccessCounterDirectives().*list =
      builderState.ParentStyle().GetCounterDirectives().*list;
  }

  inline void StyleBuilderCustom::ApplyValueCounter(StyleBuilderState &builderState, CounterList list,
                                                    const specified::CounterDirectives &value) noexcept
  {
    const auto *specified = std::get_if<SpaceSeparated<SmallList<specified::CounterDirective, 0>>>(&value);
    if (!specified)
    {
      ApplyInitialCounter(builderState, list);
      return;
    }

    List<CounterDirective> directives;
    for (const auto &directive : *specified)
    {
      const auto &name = directive.Name.Value;
      auto counterValue = static_cast<int32>(ToComputed(directive.Value, builderState).Value);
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

  inline void StyleBuilderCustom::ApplyInitialCounterIncrement(StyleBuilderState &builderState) noexcept
  {
    ApplyInitialCounter(builderState, &CounterDirectiveLists::Increment);
  }

  inline void StyleBuilderCustom::ApplyInheritCounterIncrement(StyleBuilderState &builderState) noexcept
  {
    ApplyInheritCounter(builderState, &CounterDirectiveLists::Increment);
  }

  inline void
    StyleBuilderCustom::ApplyValueCounterIncrement(StyleBuilderState &builderState,
                                                   const specified::CounterIncrement &value) noexcept
  {
    ApplyValueCounter(builderState, &CounterDirectiveLists::Increment, value.Value);
  }

  inline void StyleBuilderCustom::ApplyInitialCounterReset(StyleBuilderState &builderState) noexcept
  {
    ApplyInitialCounter(builderState, &CounterDirectiveLists::Reset);
  }

  inline void StyleBuilderCustom::ApplyInheritCounterReset(StyleBuilderState &builderState) noexcept
  {
    ApplyInheritCounter(builderState, &CounterDirectiveLists::Reset);
  }

  inline void StyleBuilderCustom::ApplyValueCounterReset(StyleBuilderState &builderState,
                                                         const specified::CounterReset &value) noexcept
  {
    ApplyValueCounter(builderState, &CounterDirectiveLists::Reset, value.Value);
  }

  inline void StyleBuilderCustom::ApplyInitialCounterSet(StyleBuilderState &builderState) noexcept
  {
    ApplyInitialCounter(builderState, &CounterDirectiveLists::Set);
  }

  inline void StyleBuilderCustom::ApplyInheritCounterSet(StyleBuilderState &builderState) noexcept
  {
    ApplyInheritCounter(builderState, &CounterDirectiveLists::Set);
  }

  inline void StyleBuilderCustom::ApplyValueCounterSet(StyleBuilderState &builderState,
                                                       const specified::CounterSet &value) noexcept
  {
    ApplyValueCounter(builderState, &CounterDirectiveLists::Set, value.Value);
  }

  inline void StyleBuilderCustom::ApplyInitialFontSize(StyleBuilderState &builderState) noexcept
  {
    auto fontDescription = builderState.GetFontDescription();
    float size = css::FontSizeForKeyword(static_cast<uint32>(ValueId::Medium),
                                         fontDescription.UseFixedDefaultSize(), builderState.GetDocument());

    if (size < 0)
    {
      return;
    }

    fontDescription.SetKeywordSizeFromIdentifier(ValueId::Medium);
    builderState.SetFontSize(fontDescription, size);
    builderState.SetFontDescription(krys::move(fontDescription));
  }

  inline void StyleBuilderCustom::ApplyInheritFontSize(StyleBuilderState &builderState) noexcept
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
  inline float StyleBuilderCustom::LargerFontSize(float size) noexcept
  {
    // FIXME: Figure out where we fall in the size ranges (xx-small to xxx-large) and scale up to
    // the next size level.
    return size * 1.2f;
  }

  // Like the previous function, but for the keyword "smaller".
  inline float StyleBuilderCustom::SmallerFontSize(float size) noexcept
  {
    // FIXME: Figure out where we fall in the size ranges (xx-small to xxx-large) and scale down to
    // the next size level.
    return size / 1.2f;
  }

  inline float StyleBuilderCustom::DetermineRubyTextSizeMultiplier(StyleBuilderState &builderState) noexcept
  {
    if (!builderState.Style().IsInterCharacterRubyPosition())
    {
      return 0.5f;
    }

    auto rubyPosition = builderState.Style().RubyPosition();
    if (rubyPosition == computed::RubyPosition::InterCharacter)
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
  inline float StyleBuilderCustom::DetermineMathDepthScale(StyleBuilderState &builderState) noexcept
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
    IsRelativeToParentFontSize(const specified::LengthPercentage<NonNegative> &size) noexcept
  {
    if (auto literal = size.GetLiteral())
    {
      return css::SwitchOnUnitType(
        literal->Unit, [](PercentageUnit) { return true; },
        [](LengthUnit unit)
        {
          return css::IsFontRelativeLength(css::ToUnitType(unit))
                 && !css::IsRootFontRelativeLength(css::ToUnitType(unit));
        });
    }
    return size.GetCalc()->Calc().GetKind() != NumericKind::Length
           || !CollectDependencies(size).Properties.empty();
  }

  inline void StyleBuilderCustom::ApplyValueFontSize(StyleBuilderState &builderState,
                                                     const specified::FontSize &value) noexcept
  {
    auto &fontDescription = builderState.GetFontDescription();
    builderState.SetFontDescriptionKeywordSizeFromIdentifier(ValueId::Invalid);

    float parentSize = builderState.ParentStyle().GetFontDescription().SpecifiedSize;
    bool parentIsAbsoluteSize = builderState.ParentStyle().GetFontDescription().IsAbsoluteSize;

    auto relativeToParent = [&](float size)
    {
      builderState.SetFontDescriptionIsAbsoluteSize(parentIsAbsoluteSize);
      return size;
    };
    auto size = krys::SwitchOn(
      value, [&](keywords::Larger) { return relativeToParent(LargerFontSize(parentSize)); },
      [&](keywords::Smaller) { return relativeToParent(SmallerFontSize(parentSize)); },
      [&](keywords::Math) { return relativeToParent(DetermineMathDepthScale(builderState) * parentSize); },
      [&](keywords::InternalRubyText)
      { return relativeToParent(DetermineRubyTextSizeMultiplier(builderState) * parentSize); },
      [&]<ValueId C>(KeywordValueConstant<C>)
      {
        builderState.SetFontDescriptionIsAbsoluteSize(false);
        builderState.SetFontDescriptionKeywordSizeFromIdentifier(C);
        return css::FontSizeForKeyword(static_cast<uint32>(C), fontDescription.UseFixedDefaultSize(),
                                       builderState.GetDocument());
      },
      [&](const specified::LengthPercentage<NonNegative> &length)
      {
        builderState.SetFontDescriptionIsAbsoluteSize(parentIsAbsoluteSize
                                                      || !IsRelativeToParentFontSize(length));
        return Evaluate<float>(ToComputed(length, builderState.CssToLengthConversionData().CopyForFontSize()),
                               parentSize, ZoomNeeded {});
      });

    if (size < 0)
    {
      return;
    }

    builderState.SetFontDescriptionFontSize(std::min(MaximumAllowedFontSize, size));
  }

  // For the color property, "currentcolor" is actually the inherited computed color.
  inline void StyleBuilderCustom::ApplyValueColor(StyleBuilderState &builderState,
                                                  const specified::Color &value) noexcept
  {
    auto color = ToComputed<computed::Color>(value, builderState);
    builderState.Style().SetColor(color.ResolveColor(builderState.ParentStyle().Color()));

    builderState.Style().SetDisallowsFastPathInheritance();
    builderState.Style().SetHasExplicitlySetColor(builderState.IsAuthorOrigin());
  }

  inline void StyleBuilderCustom::ApplyInitialColor(StyleBuilderState &builderState) noexcept
  {
    builderState.Style().SetColor(ComputedStyle::InitialColor());

    builderState.Style().SetDisallowsFastPathInheritance();
    builderState.Style().SetHasExplicitlySetColor(builderState.IsAuthorOrigin());
  }

  inline void StyleBuilderCustom::ApplyInheritColor(StyleBuilderState &builderState) noexcept
  {
    builderState.Style().SetColor(builderState.ParentStyle().Color());

    builderState.Style().SetDisallowsFastPathInheritance();
    builderState.Style().SetHasExplicitlySetColor(builderState.IsAuthorOrigin());
  }

#undef KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS
}
