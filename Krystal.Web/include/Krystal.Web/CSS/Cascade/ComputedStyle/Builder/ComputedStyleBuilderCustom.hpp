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
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Fonts/FontsParsing.hpp"
#include "Krystal.Web/CSS/Fonts/Specified/FontSize.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Properties/PropertyTraits.hpp"
#include "Krystal.Web/CSS/Values/Computed/CoordinatedValueListValue.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrDefaultConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrNoneConversion.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/CSS/Values/Keywords/PlatformKeywords.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/ComputedStyleDependencies.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitInfo.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Viewport/Specified/Zoom.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Text/TextSpacing.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::css
{
#define KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(property)                                                      \
  static void ApplyInherit##property(ComputationContext &) noexcept;                                         \
  static void ApplyInitial##property(ComputationContext &) noexcept;                                         \
  static void ApplyValue##property(ComputationContext &,                                                     \
                                   const css::PropertySpecified<css::PropertyId::property> &) noexcept

  // Note that we assume the CSS parser only allows valid values.
  class ComputedStyleBuilderCustom
  {
  public:
    // Custom handling of inherit, initial and value setting.
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(Color);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(FontSize);
    KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS(Zoom);

    /// @brief Applies what the system font @p keyword, set by a `font` shorthand such as `font: caption`,
    /// sets the longhand @p id to; returns false for the longhands it leaves at their initial value.
    KRYS_NODISCARD static bool ApplySystemFont(PropertyId id, ComputationContext &,
                                               KeywordId keyword) noexcept;

  private:
    static void ApplyZoom(ComputationContext &, computed::Zoom) noexcept;

    KRYS_NODISCARD static float LargerFontSize(float size) noexcept;

    KRYS_NODISCARD static float SmallerFontSize(float size) noexcept;

    KRYS_NODISCARD static float DetermineRubyTextSizeMultiplier(ComputationContext &) noexcept;

    KRYS_NODISCARD static float DetermineMathDepthScale(ComputationContext &) noexcept;
  };

  // MARK: - CoordinatedValueList Utilities

  template <auto propertyID, auto listMutableGetter, typename ListType>
  void ApplyInitialCoordinatedValueListProperty(ComputationContext &context) noexcept
  {
    using PropertyAccessor = CoordinatedValueListPropertyAccessor<propertyID>;

    auto &list = (context.Style().*listMutableGetter)();
    krys_debug_assert(list.ComputedLength() > 0);

    PropertyAccessor {list[0]}.Set(PropertyAccessor::Initial());

    for (size_t i = 0; i < list.ComputedLength(); ++i)
    {
      PropertyAccessor {list[i]}.Clear();
    }
  }

  template <auto propertyID, auto listMutableGetter, auto listGetter, typename ListType>
  void ApplyInheritCoordinatedValueListProperty(ComputationContext &context) noexcept
  {
    using PropertyAccessor = CoordinatedValueListPropertyAccessor<propertyID>;
    using ConstPropertyAccessor = CoordinatedValueListPropertyConstAccessor<propertyID>;

    auto &list = (context.Style().*listMutableGetter)();
    auto &parentList = (context.ParentStyle().*listGetter)();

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
  void ApplyValueCoordinatedValueListProperty(ComputationContext &context,
                                              const CommaSeparated<SmallList<Specified, 0>> &value) noexcept
  {
    using PropertyAccessor = CoordinatedValueListPropertyAccessor<propertyID>;

    auto &list = (context.Style().*listMutableGetter)();

    size_t i = 0;
    for (const auto &item : value)
    {
      if (i >= list.ComputedLength())
      {
        list.Append(typename ListType::value_type {});
      }

      PropertyAccessor {list[i]}.Set(ToComputed<ItemType>(item, context));
      ++i;
    }

    for (; i < list.ComputedLength(); ++i)
    {
      PropertyAccessor {list[i]}.Clear();
    }
  }

  // MARK: - Custom conversions

  inline void ComputedStyleBuilderCustom::ApplyZoom(ComputationContext &context, computed::Zoom zoom) noexcept
  {
    // The used zoom is the parent's times this one, which setting the zoom multiplies it by.
    auto &style = context.Style();
    bool changed = style.SetUsedZoom(context.ParentStyle().UsedZoom());
    changed |= style.SetZoom(zoom);
    if (changed)
    {
      context.Font().Invalidate();
    }
  }

  inline void ComputedStyleBuilderCustom::ApplyInitialZoom(ComputationContext &context) noexcept
  {
    ApplyZoom(context, css::computed::InitialZoom());
  }

  inline void ComputedStyleBuilderCustom::ApplyInheritZoom(ComputationContext &context) noexcept
  {
    ApplyZoom(context, context.ParentStyle().Zoom());
  }

  inline void ComputedStyleBuilderCustom::ApplyValueZoom(ComputationContext &context,
                                                         const specified::Zoom &value) noexcept
  {
    auto zoom = krys::SwitchOn(
      value, [&](const computed::Zoom::Number::CSS &number) -> computed::Zoom
      { return ToComputed<computed::Zoom::Number>(number, context); },
      [&](const computed::Zoom::Percentage::CSS &percentage) -> computed::Zoom
      { return ToComputed<computed::Zoom::Percentage>(percentage, context); });
    // A zoom of 0 is treated as 1, for web compatibility.
    // @see https://drafts.csswg.org/css-viewport-1/#propdef-zoom
    ApplyZoom(context, zoom.IsZero() ? computed::InitialZoom() : zoom);
  }

  inline bool ComputedStyleBuilderCustom::ApplySystemFont(PropertyId id, ComputationContext &context,
                                                          KeywordId keyword) noexcept
  {
    krys_debug_assert(parse_property::IsSystemFontShorthand(keyword));
    const auto &font =
      context.GetDocument().GetSettings().Values.SystemFonts[parse_property::LowerFontShorthand(keyword)];
    switch (id)
    {
      case PropertyId::FontFamily:
        // The host's family for the keyword, or else the standard family.
        if (font.Family == null || font.Family.View().empty())
        {
          context.Font().Set(computed::InitialFontFamily());
        }
        else
        {
          context.Font().Set(computed::FontFamily {font.Family, computed::FontFamilyKind::Specified});
        }
        return true;
      case PropertyId::FontSize:
        context.Font().SetAbsoluteSize(font.Size >= 0 ? static_cast<float>(font.Size)
                                                      : context.Font().Description().SpecifiedSize);
        return true;
      case PropertyId::FontWeight: context.Font().Set(computed::FontWeight {font.Weight}); return true;
      default:                     return false;
    }
  }

  inline void ComputedStyleBuilderCustom::ApplyInitialFontSize(ComputationContext &context) noexcept
  {
    context.Font().SetSizeKeyword(KeywordId::Medium);
  }

  inline void ComputedStyleBuilderCustom::ApplyInheritFontSize(ComputationContext &context) noexcept
  {
    context.Font().InheritSize();
  }

  // When the CSS keyword "larger" is used, this function will attempt to match within the keyword
  // table, and failing that, will simply multiply by 1.2.
  inline float ComputedStyleBuilderCustom::LargerFontSize(float size) noexcept
  {
    // FIXME: Figure out where we fall in the size ranges (xx-small to xxx-large) and scale up to
    // the next size level.
    return size * 1.2f;
  }

  // Like the previous function, but for the keyword "smaller".
  inline float ComputedStyleBuilderCustom::SmallerFontSize(float size) noexcept
  {
    // FIXME: Figure out where we fall in the size ranges (xx-small to xxx-large) and scale down to
    // the next size level.
    return size / 1.2f;
  }

  inline float
    ComputedStyleBuilderCustom::DetermineRubyTextSizeMultiplier(ComputationContext &context) noexcept
  {
    // In a vertical ruby container, `inter-character` is the same as `over`.
    bool isInterCharacter = context.Style().RubyPosition() == computed::RubyPosition::InterCharacter
                            && !context.ParentStyle().GetWritingMode().IsVerticalTypographic();
    return isInterCharacter ? 0.3f : 0.5f;
  }

  /// @see https://w3c.github.io/mathml-core/#the-math-script-level-property
  inline float ComputedStyleBuilderCustom::DetermineMathDepthScale(ComputationContext &context) noexcept
  {
    // Each level down is 0.71 times the size, and each level up as much bigger.
    double levels =
      static_cast<double>(context.Style().MathDepth().Value) - context.ParentStyle().MathDepth().Value;
    return static_cast<float>(std::min<double>(std::pow(0.71f, levels), MaximumAllowedFontSize));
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

  inline void ComputedStyleBuilderCustom::ApplyValueFontSize(ComputationContext &context,
                                                             const specified::FontSize &value) noexcept
  {
    auto &font = context.Font();
    float parentSize = context.ParentStyle().GetFontDescription().SpecifiedSize;

    krys::SwitchOn(
      value, [&](keywords::Larger) { font.SetRelativeSize(LargerFontSize(parentSize)); },
      [&](keywords::Smaller) { font.SetRelativeSize(SmallerFontSize(parentSize)); },
      [&](keywords::Math) { font.SetRelativeSize(DetermineMathDepthScale(context) * parentSize); },
      [&](keywords::InternalRubyText)
      { font.SetRelativeSize(DetermineRubyTextSizeMultiplier(context) * parentSize); },
      [&]<KeywordId C>(Keyword<C>) { font.SetSizeKeyword(C); },
      [&](const specified::LengthPercentage<NonNegative> &length)
      {
        // The font size is computed without the zoom, which the font gets when it's used.
        auto size = css::ToUsed<float>(ToComputed(length, context.ToLengthConversionData().CopyForFontSize()),
                                       parentSize, ZoomFactor {1.0f, 1.0f});
        if (IsRelativeToParentFontSize(length))
        {
          font.SetRelativeSize(size);
        }
        else
        {
          font.SetAbsoluteSize(size);
        }
      });
  }

  // For the color property, "currentcolor" is actually the inherited computed color.
  inline void ComputedStyleBuilderCustom::ApplyValueColor(ComputationContext &context,
                                                          const specified::Color &value) noexcept
  {
    auto color = ToComputed<computed::Color>(value, context);
    context.Style().SetColor(color.ResolveColor(context.ParentStyle().Color()));

    context.Style().SetDisallowsInheritanceFastPath();
    context.Style().SetHasExplicitlySetColor(context.IsAuthorOrigin());
  }

  inline void ComputedStyleBuilderCustom::ApplyInitialColor(ComputationContext &context) noexcept
  {
    context.Style().SetColor(css::computed::InitialColor());

    context.Style().SetDisallowsInheritanceFastPath();
    context.Style().SetHasExplicitlySetColor(context.IsAuthorOrigin());
  }

  inline void ComputedStyleBuilderCustom::ApplyInheritColor(ComputationContext &context) noexcept
  {
    context.Style().SetColor(context.ParentStyle().Color());

    context.Style().SetDisallowsInheritanceFastPath();
    context.Style().SetHasExplicitlySetColor(context.IsAuthorOrigin());
  }

#undef KRYS_DECLARE_PROPERTY_CUSTOM_HANDLERS
}
