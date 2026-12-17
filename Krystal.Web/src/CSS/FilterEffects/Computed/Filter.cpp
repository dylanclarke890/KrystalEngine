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

#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/FilterEffects/Specified/Filter.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/BlurFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/BrightnessFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/ContrastFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/DropShadowFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/FilterReference.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/GrayscaleFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/HueRotateFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/InvertFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/OpacityFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/SaturateFunction.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/SepiaFunction.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Graphics/Filters/FilterFunctions.hpp"
#include <algorithm>
#include <ranges>

namespace krys::web::css
{
  namespace
  {
    /// @brief @p shadow as a Krystal.Paint function, which knows its effects; its colour doesn't matter.
    KRYS_NODISCARD krys::FilterFunction ShadowFunctionOf(const computed::DropShadowFilter &shadow) noexcept
    {
      return krys::FilterFunction::DropShadow(shadow.Location, shadow.StdDeviation, {});
    }
  }

  krys::FilterFunction ZoomedFilterFunction(const krys::FilterFunction &function, float zoom) noexcept
  {
    using Kind = krys::FilterFunction::Kind;
    switch (function.Type)
    {
      case Kind::Blur: return krys::FilterFunction::Blur(function.Amount * zoom);
      case Kind::DropShadow:
        return krys::FilterFunction::DropShadow(
          {RoundToInt(static_cast<float>(function.Offset.X()) * zoom),
           RoundToInt(static_cast<float>(function.Offset.Y()) * zoom)},
          RoundToInt(static_cast<float>(function.ShadowStandardDeviation()) * zoom), function.ShadowColour);
      default: return function;
    }
  }

  Maybe<List<krys::FilterFunction>> ToFilterFunctions(const computed::Filter &filter,
                                                      const ComputedStyle &style) noexcept
  {
    auto zoom = style.UsedZoomForLength().Value;
    List<krys::FilterFunction> functions;
    for (const auto &value : filter)
    {
      if (const auto *function = value.Function())
      {
        functions.push_back(ZoomedFilterFunction(*function, zoom));
      }
      else if (const auto *shadow = value.DropShadow())
      {
        functions.push_back(ZoomedFilterFunction(shadow->Resolved(style.Color()), zoom));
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
      [](const DropShadowFilter &shadow) { return krys::IsIdentity(css::ShadowFunctionOf(shadow)); },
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

  IntOutsets FilterValue::Outsets(float zoom) const noexcept
  {
    return krys::SwitchOn(
      Value, [&](const krys::FilterFunction &function)
      { return web::Outsets(css::ZoomedFilterFunction(function, zoom)); }, [&](const DropShadowFilter &shadow)
      { return web::Outsets(css::ZoomedFilterFunction(css::ShadowFunctionOf(shadow), zoom)); },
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

  IntOutsets Filter::Outsets(float zoom) const noexcept
  {
    IntOutsets outsets;
    for (const auto &value : *this)
    {
      outsets += value.Outsets(zoom);
    }
    return outsets;
  }
}

namespace krys::web::css
{
  namespace
  {
    /// @brief @p from blended into @p to, either of which is missing (not both), which is the identity.
    KRYS_NODISCARD computed::FilterValue BlendFilterValues(const computed::FilterValue *from,
                                                           const computed::FilterValue *to,
                                                           const lerp::Context &context) noexcept
    {
      krys_debug_assert(from || to);
      if (from && to && !from->IsSameKind(*to))
      {
        return *to;
      }

      const auto &either = to ? *to : *from;
      if (either.Function())
      {
        return computed::FilterValue {
          web::Blend(from ? from->Function() : nullptr, to ? to->Function() : nullptr, context)};
      }
      if (either.DropShadow())
      {
        // Shadows blend their colours resolved against each end's current colour.
        Maybe<krys::FilterFunction> fromShadow;
        if (from)
        {
          fromShadow = from->DropShadow()->Resolved(context.FromStyle.Color());
        }
        Maybe<krys::FilterFunction> toShadow;
        if (to)
        {
          toShadow = to->DropShadow()->Resolved(context.ToStyle.Color());
        }
        auto blended =
          web::Blend(fromShadow ? &*fromShadow : nullptr, toShadow ? &*toShadow : nullptr, context);
        return computed::DropShadowFilter {.Location = blended.Offset,
                                           .StdDeviation = blended.ShadowStandardDeviation(),
                                           .Colour = computed::Color {blended.ShadowColour}};
      }
      // References don't interpolate (CanBlend), so they're swapped halfway.
      return context.Progress > 0.5 && to ? *to : (from ? *from : *to);
    }
  }
}

namespace krys::web::css::traits
{
  specified::FilterData ToSpecified<specified::FilterData>::operator()(const computed::FilterValue &value,
                                                                       const ComputedStyle &style) noexcept
  {
    using Kind = krys::FilterFunction::Kind;
    return krys::SwitchOn(
      value.Value,
      [&](const krys::FilterFunction &function) -> specified::FilterData
      {
        switch (function.Type)
        {
          case Kind::Grayscale:
            return specified::FilterData {specified::GrayscaleFunction {css::ToSpecifiedGrayscale(function)}};
          case Kind::Sepia:
            return specified::FilterData {specified::SepiaFunction {css::ToSpecifiedSepia(function)}};
          case Kind::Saturate:
            return specified::FilterData {specified::SaturateFunction {css::ToSpecifiedSaturate(function)}};
          case Kind::HueRotate:
            return specified::FilterData {specified::HueRotateFunction {css::ToSpecifiedHueRotate(function)}};
          case Kind::Invert:
            return specified::FilterData {specified::InvertFunction {css::ToSpecifiedInvert(function)}};
          case Kind::Opacity:
            return specified::FilterData {specified::OpacityFunction {css::ToSpecifiedOpacity(function)}};
          case Kind::Brightness:
            return specified::FilterData {
              specified::BrightnessFunction {css::ToSpecifiedBrightness(function)}};
          case Kind::Contrast:
            return specified::FilterData {specified::ContrastFunction {css::ToSpecifiedContrast(function)}};
          case Kind::Blur:
            return specified::FilterData {specified::BlurFunction {css::ToSpecifiedBlur(function)}};
          case Kind::DropShadow: break;
        }
        krys_unreachable();
      },
      [&](const computed::DropShadowFilter &shadow) -> specified::FilterData
      {
        return specified::FilterData {
          specified::DropShadowFunction {css::ToSpecifiedDropShadow(shadow, style)}};
      },
      [&](const computed::FilterReference &reference) -> specified::FilterData
      {
        return specified::FilterData {
          Indirect<specified::FilterReference> {css::ToSpecifiedFilterReference(reference, style)}};
      });
  }

  computed::FilterValue
    ToComputed<computed::FilterValue>::operator()(const specified::FilterData &value,
                                                  const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [&](const Indirect<specified::FilterReference> &reference) -> computed::FilterValue
      { return css::CreateFilterValue(*reference, context); },
      [&](const auto &function) -> computed::FilterValue
      { return css::CreateFilterValue(function, context); });
  }

  specified::Filter ToSpecified<specified::Filter>::operator()(const computed::Filter &value,
                                                               const ComputedStyle &style) noexcept
  {
    return krys::SwitchOn(
      value, [&](keywords::None keyword) -> specified::Filter { return keyword; },
      [&](const computed::FilterValueList &list) -> specified::Filter
      {
        return specified::FilterValueList(
          std::from_range,
          list
            | std::views::transform([&](const computed::FilterValue &value)
                                    { return css::ToSpecified<specified::FilterData>(value, style); }));
      });
  }

  computed::Filter ToComputed<computed::Filter>::operator()(const specified::Filter &value,
                                                            const ComputationContext &context) noexcept
  {
    return krys::SwitchOn(
      value, [&](keywords::None keyword) -> computed::Filter { return keyword; },
      [&](const specified::FilterValueList &list) -> computed::Filter
      {
        return computed::FilterValueList(
          std::from_range,
          list
            | std::views::transform([&](const specified::FilterData &value)
                                    { return css::ToComputed<computed::FilterValue>(value, context); }));
      });
  }

  void Serialise<computed::Filter>::operator()(StringBuilder &builder, const computed::Filter &value,
                                               const ComputedStyle &style) noexcept
  {
    css::Serialise(builder, css::ToSpecified<specified::Filter>(value, style));
  }

  /// @see https://drafts.csswg.org/filter-effects-1/#interpolation-of-filters
  bool Blend<computed::Filter>::CanBlend(const computed::Filter &from, const computed::Filter &to,
                                         const BlendingContext &context) noexcept
  {
    // We can't interpolate between lists if a reference filter is involved.
    if (from.HasReferenceFilter() || to.HasReferenceFilter())
    {
      return false;
    }

    // Additive and accumulative composition will always yield interpolation.
    if (context.CompositeOperation != CompositeOperation::Replace)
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

  computed::Filter Blend<computed::Filter>::operator()(const computed::Filter &from,
                                                       const computed::Filter &to,
                                                       const lerp::Context &context) noexcept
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
      return keywords::None {};
    }

    return computed::Filter {krys::move(blendedFilterList)};
  }
}
