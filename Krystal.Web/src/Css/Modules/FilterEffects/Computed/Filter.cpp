/*
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/FilterEffects/Computed/Filter.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/BlurFunction.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/BrightnessFunction.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/ContrastFunction.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/DropShadowFunction.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/FilterReference.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/GrayscaleFunction.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/HueRotateFunction.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/InvertFunction.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/OpacityFunction.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/SaturateFunction.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/SepiaFunction.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/FilterValue.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::style
{
  namespace
  {
    /// @brief @p shadow as a Krystal.Paint function, which knows its effects; its colour doesn't matter.
    KRYS_NODISCARD krys::FilterFunction
      ShadowFunctionOf(const css::computed::DropShadowFilter &shadow) noexcept
    {
      return krys::FilterFunction::DropShadow(shadow.Location, shadow.StdDeviation, {});
    }
  }

  // MARK: - Conversions
  // MARK: (FilterValue)
  css::specified::FilterData
    ToCSS<css::computed::FilterValue>::operator()(const css::computed::FilterValue &value,
                                                  const RenderStyle &style) noexcept
  {
    using Kind = krys::FilterFunction::Kind;
    return krys::SwitchOn(
      value.Value,
      [&](const krys::FilterFunction &function) -> css::specified::FilterData
      {
        switch (function.Type)
        {
          case Kind::Grayscale:
            return css::specified::FilterData {
              css::specified::GrayscaleFunction {ToCSSGrayscale(function, style)}};
          case Kind::Sepia:
            return css::specified::FilterData {css::specified::SepiaFunction {ToCSSSepia(function, style)}};
          case Kind::Saturate:
            return css::specified::FilterData {
              css::specified::SaturateFunction {ToCSSSaturate(function, style)}};
          case Kind::HueRotate:
            return css::specified::FilterData {
              css::specified::HueRotateFunction {ToCSSHueRotate(function, style)}};
          case Kind::Invert:
            return css::specified::FilterData {css::specified::InvertFunction {ToCSSInvert(function, style)}};
          case Kind::Opacity:
            return css::specified::FilterData {
              css::specified::OpacityFunction {ToCSSOpacity(function, style)}};
          case Kind::Brightness:
            return css::specified::FilterData {
              css::specified::BrightnessFunction {ToCSSBrightness(function, style)}};
          case Kind::Contrast:
            return css::specified::FilterData {
              css::specified::ContrastFunction {ToCSSContrast(function, style)}};
          case Kind::Blur:
            return css::specified::FilterData {css::specified::BlurFunction {ToCSSBlur(function, style)}};
          case Kind::DropShadow: break;
        }
        krys_unreachable();
      },
      [&](const css::computed::DropShadowFilter &shadow) -> css::specified::FilterData
      {
        return css::specified::FilterData {
          css::specified::DropShadowFunction {ToCSSDropShadow(shadow, style)}};
      },
      [&](const css::computed::FilterReference &reference) -> css::specified::FilterData
      {
        return css::specified::FilterData {
          css::specified::FilterReference {ToCSSFilterReference(reference, style)}};
      });
  }

  css::computed::FilterValue
    ToStyle<css::specified::FilterData>::operator()(const css::specified::FilterData &value,
                                                    const BuilderState &state) noexcept
  {
    return krys::SwitchOn(value, [&](const auto &function) -> css::computed::FilterValue
                          { return CreateFilterValue(function, state); });
  }

  // MARK: (Filter)
  css::specified::Filter ToCSS<css::computed::Filter>::operator()(const css::computed::Filter &value,
                                                                  const RenderStyle &style) noexcept
  {
    return krys::SwitchOn(
      value, [&](css::keywords::None keyword) -> css::specified::Filter { return keyword; },
      [&](const css::computed::FilterValueList &list) -> css::specified::Filter
      {
        return css::specified::FilterValueList(
          std::from_range, list
                             | std::views::transform([&](const css::computed::FilterValue &value)
                                                     { return ConvertToCSS(value, style); }));
      });
  }

  css::computed::Filter ToStyle<css::specified::Filter>::operator()(const css::specified::Filter &value,
                                                                    const BuilderState &state) noexcept
  {
    return krys::SwitchOn(
      value, [&](css::keywords::None keyword) -> css::computed::Filter { return keyword; },
      [&](const css::specified::FilterValueList &list) -> css::computed::Filter
      {
        return css::computed::FilterValueList(
          std::from_range, list
                             | std::views::transform([&](const css::specified::FilterData &value)
                                                     { return ConvertToStyle(value, state); }));
      });
  }

  css::computed::Filter
    CSSValueConversion<css::computed::Filter>::operator()(BuilderState &state,
                                                          const css::Value &value) noexcept
  {
    if (value.ValueId() == css::ValueId::None)
    {
      return css::keywords::None {};
    }

    const auto *filter = RequiredDowncast<css::FilterValue>(state, value);
    if (!filter)
    {
      return css::keywords::None {};
    }

    return ConvertToStyle(filter->GetFilter(), state);
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::Filter>::operator()(css::ValuePool &, const RenderStyle &style,
                                                        const css::computed::Filter &value) noexcept
  {
    return css::FilterValue::Create(ConvertToCSS(value, style));
  }

  // MARK: - Serialization
  void Serialiser<css::computed::Filter>::operator()(StringBuilder &builder,
                                                     const css::SerialisationContext &context,
                                                     const RenderStyle &style,
                                                     const css::computed::Filter &value) noexcept
  {
    css::Serialise(builder, context, ConvertToCSS(value, style));
  }

  // MARK: - Blending
  namespace
  {
    /// @brief @p from blended into @p to, either of which is missing (not both), which is the identity.
    KRYS_NODISCARD css::computed::FilterValue BlendFilterValues(const css::computed::FilterValue *from,
                                                                const css::computed::FilterValue *to,
                                                                const BlendingContext &context) noexcept
    {
      krys_debug_assert(from || to);
      if (from && to && !from->IsSameKind(*to))
      {
        return *to;
      }

      const auto &either = to ? *to : *from;
      if (either.Function())
      {
        return css::computed::FilterValue {
          web::Blend(from ? from->Function() : nullptr, to ? to->Function() : nullptr, context)};
      }
      if (either.DropShadow())
      {
        // Shadows blend their colours resolved against each end's current colour.
        Maybe<krys::FilterFunction> fromShadow;
        if (from)
        {
          fromShadow = from->DropShadow()->Resolved(context.FromCurrentColor);
        }
        Maybe<krys::FilterFunction> toShadow;
        if (to)
        {
          toShadow = to->DropShadow()->Resolved(context.ToCurrentColor);
        }
        auto blended =
          web::Blend(fromShadow ? &*fromShadow : nullptr, toShadow ? &*toShadow : nullptr, context);
        return css::computed::DropShadowFilter {.Location = blended.Offset,
                                                .StdDeviation = blended.ShadowStandardDeviation(),
                                                .Colour = css::computed::Color {blended.ShadowColour}};
      }
      // References don't interpolate (CanBlend), so they're swapped halfway.
      return context.Progress > 0.5 && to ? *to : (from ? *from : *to);
    }
  }

  // https://drafts.csswg.org/filter-effects-1/#interpolation-of-filters
  bool Blending<css::computed::Filter>::CanBlend(const css::computed::Filter &from,
                                                 const css::computed::Filter &to,
                                                 CompositeOperation compositeOperation) noexcept
  {
    // We can't interpolate between lists if a reference filter is involved.
    if (from.HasReferenceFilter() || to.HasReferenceFilter())
    {
      return false;
    }

    // Additive and accumulative composition will always yield interpolation.
    if (compositeOperation != CompositeOperation::Replace)
    {
      return true;
    }

    // Lists interpolate when they start with the same functions, so either being empty is fine.
    const auto &fromList = from._value;
    const auto &toList = to._value;
    for (size_t i = 0, length = std::min(fromList.size(), toList.size()); i < length; ++i)
    {
      if (!fromList[i].IsSameKind(toList[i]))
      {
        return false;
      }
    }
    return true;
  }

  css::computed::Filter Blending<css::computed::Filter>::Blend(const css::computed::Filter &from,
                                                               const css::computed::Filter &to,
                                                               const BlendingContext &context) noexcept
  {
    using FilterList = std::remove_cvref_t<decltype(from._value)>;
    const auto &fromList = from._value;
    const auto &toList = to._value;
    const auto fromLength = fromList.size();
    const auto toLength = toList.size();

    auto blendedFilterList = [&]() -> FilterList
    {
      // Adding the lists appends one to the other.
      if (context.CompositeOperation == CompositeOperation::Add)
      {
        krys_debug_assert(context.Progress == 1.0);
        return FilterList {FilterList::Container(
          std::from_range,
          std::views::iota(0uz, fromLength + toLength)
            | std::views::transform(
              [&](auto index)
              { return index < fromLength ? fromList[index] : toList[index - fromLength]; }))};
      }

      if (context.IsDiscrete)
      {
        krys_debug_assert(!context.Progress || context.Progress == 1.0);
        return context.Progress ? toList : fromList;
      }

      // A function missing from the shorter list is blended with the identity.
      return FilterList {FilterList::Container(
        std::from_range, std::views::iota(0uz, std::max(fromLength, toLength))
                           | std::views::transform(
                             [&](auto index)
                             {
                               return BlendFilterValues(index < fromLength ? &fromList[index] : nullptr,
                                                        index < toLength ? &toList[index] : nullptr, context);
                             }))};
    }();

    if (blendedFilterList.empty())
    {
      return css::keywords::None {};
    }

    return css::computed::Filter {krys::move(blendedFilterList)};
  }

  // MARK: - Platform
  Maybe<List<krys::FilterFunction>> ToFilterFunctions(const css::computed::Filter &filter,
                                                      const RenderStyle &style) noexcept
  {
    List<krys::FilterFunction> functions;
    for (const auto &value : filter)
    {
      if (const auto *function = value.Function())
      {
        functions.push_back(*function);
      }
      else if (const auto *shadow = value.DropShadow())
      {
        functions.push_back(shadow->Resolved(style.Color()));
      }
      else
      {
        return null;
      }
    }
    return functions;
  }
}

namespace krys::web::css::computed
{
  krys::FilterFunction DropShadowFilter::Resolved(const krys::Colour &currentColour) const noexcept
  {
    return krys::FilterFunction::DropShadow(Location, StdDeviation, Colour.ResolveColor(currentColour));
  }

  bool FilterValue::IsSameKind(const FilterValue &other) const noexcept
  {
    if (Value.index() != other.Value.index())
    {
      return false;
    }
    const auto *function = Function();
    return !function || function->Type == other.Function()->Type;
  }

  bool FilterValue::IsIdentity() const noexcept
  {
    return krys::SwitchOn(
      Value, [](const krys::FilterFunction &function) { return krys::IsIdentity(function); },
      [](const DropShadowFilter &shadow) { return krys::IsIdentity(style::ShadowFunctionOf(shadow)); },
      [](const FilterReference &) { return false; });
  }

  bool FilterValue::AffectsOpacity() const noexcept
  {
    const auto *function = Function();
    return !function || krys::AffectsOpacity(*function);
  }

  bool FilterValue::MovesPixels() const noexcept
  {
    const auto *function = Function();
    return !function || krys::MovesPixels(*function);
  }

  IntOutsets FilterValue::Outsets() const noexcept
  {
    return krys::SwitchOn(
      Value, [](const krys::FilterFunction &function) { return web::Outsets(function); },
      [](const DropShadowFilter &shadow) { return web::Outsets(style::ShadowFunctionOf(shadow)); },
      [](const FilterReference &) { return IntOutsets {}; });
  }

  bool Filter::HasReferenceFilter() const noexcept
  {
    return std::ranges::any_of(*this, [](const FilterValue &value) { return value.Reference(); });
  }

  bool Filter::IsReferenceFilter() const noexcept
  {
    return size() == 1 && front().Reference();
  }

  bool Filter::HasFilterThatRequiresRepaintForCurrentColorChange() const noexcept
  {
    return std::ranges::any_of(*this,
                               [](const FilterValue &value)
                               {
                                 const auto *shadow = value.DropShadow();
                                 return shadow && shadow->Colour.ContainsCurrentColor();
                               });
  }

  bool Filter::HasFilterThatAffectsOpacity() const noexcept
  {
    return std::ranges::any_of(*this, [](const FilterValue &value) { return value.AffectsOpacity(); });
  }

  bool Filter::HasFilterThatMovesPixels() const noexcept
  {
    return std::ranges::any_of(*this, [](const FilterValue &value) { return value.MovesPixels(); });
  }

  bool Filter::HasFilterThatShouldBeRestrictedBySecurityOrigin() const noexcept
  {
    // FIXME: Only references to filters that read other pixels (convolutions, displacement maps, morphology
    // and lighting) need to be.
    return HasReferenceFilter();
  }

  IntOutsets Filter::Outsets() const noexcept
  {
    IntOutsets outsets;
    for (const auto &value : *this)
    {
      outsets += value.Outsets();
    }
    return outsets;
  }
}
