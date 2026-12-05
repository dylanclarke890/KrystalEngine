/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Strings/StringAtom.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Paint/FilterFunction.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxExtents.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web
{
  namespace css::specified
  {
    struct Filter;
    struct FilterData;
  }
}

namespace krys::web::css::computed
{
  /// @brief A `drop-shadow()`, whose colour may be the current colour.
  /// @see https://drafts.csswg.org/filter-effects-1/#funcdef-filter-drop-shadow
  struct DropShadowFilter
  {
    PointI Location;
    int32 StdDeviation {0};
    css::computed::Color Colour;

    /// @brief The shadow, its colour resolved against @p currentColour.
    KRYS_NODISCARD krys::FilterFunction Resolved(const krys::Colour &currentColour) const noexcept;

    KRYS_NODISCARD bool operator==(const DropShadowFilter &) const noexcept = default;
  };

  /// @brief A `url()` reference to an SVG `<filter>`, and the fragment that names it.
  /// @note FIXME: Filters in other documents (the reference would load the document).
  struct FilterReference
  {
    css::computed::Url Url;
    StringAtom Fragment;

    KRYS_NODISCARD bool operator==(const FilterReference &other) const noexcept
    {
      return Url == other.Url;
    }
  };

  // Any <filter-function> or a reference to filter via <url>.
  // https://drafts.csswg.org/filter-effects-1/#typedef-filter-function
  // A drop shadow is a `DropShadowFilter`, since its colour may be the current colour; the other functions
  // are Krystal.Paint's.
  struct FilterValue
  {
    Variant<krys::FilterFunction, DropShadowFilter, FilterReference> Value;

    FilterValue(krys::FilterFunction function) noexcept : Value {krys::move(function)}
    {
      krys_debug_assert(function.Type != krys::FilterFunction::Kind::DropShadow);
    }

    FilterValue(DropShadowFilter shadow) noexcept : Value {krys::move(shadow)}
    {
    }

    FilterValue(FilterReference reference) noexcept : Value {krys::move(reference)}
    {
    }

    KRYS_NODISCARD const krys::FilterFunction *Function() const noexcept
    {
      return std::get_if<krys::FilterFunction>(&Value);
    }

    KRYS_NODISCARD const DropShadowFilter *DropShadow() const noexcept
    {
      return std::get_if<DropShadowFilter>(&Value);
    }

    KRYS_NODISCARD const FilterReference *Reference() const noexcept
    {
      return std::get_if<FilterReference>(&Value);
    }

    /// @brief Whether the value and @p other are the same function (or both references), whatever their
    /// values, so they interpolate.
    KRYS_NODISCARD bool IsSameKind(const FilterValue &other) const noexcept;

    /// @brief Whether the function leaves what's drawn as it is; false for a reference, whose filter must
    /// be looked at.
    KRYS_NODISCARD bool IsIdentity() const noexcept;

    KRYS_NODISCARD bool AffectsOpacity() const noexcept;

    KRYS_NODISCARD bool MovesPixels() const noexcept;

    /// @brief How far past what's drawn the function draws; nothing for a reference, whose filter must be
    /// looked at.
    KRYS_NODISCARD IntOutsets Outsets() const noexcept;

    KRYS_NODISCARD bool operator==(const FilterValue &) const noexcept = default;
  };

  // <filter-value-list> = [ <filter-function> | <url> ]+
  // https://drafts.csswg.org/filter-effects-1/#typedef-filter-value-list
  using FilterValueList = css::SpaceSeparatedFixedList<FilterValue>;

  // <'filter'> = none | <filter-value-list>
  // https://drafts.csswg.org/filter-effects-1/#propdef-filter
  struct Filter : css::ListOrNone<FilterValueList>
  {
    friend struct style::Blending<Filter>;

    using css::ListOrNone<FilterValueList>::ListOrNone;

    KRYS_NODISCARD bool HasFilterThatRequiresRepaintForCurrentColorChange() const noexcept;

    KRYS_NODISCARD bool HasFilterThatAffectsOpacity() const noexcept;

    KRYS_NODISCARD bool HasFilterThatMovesPixels() const noexcept;

    KRYS_NODISCARD bool HasFilterThatShouldBeRestrictedBySecurityOrigin() const noexcept;

    KRYS_NODISCARD bool HasReferenceFilter() const noexcept;

    KRYS_NODISCARD bool IsReferenceFilter() const noexcept;

    /// @brief How far past what's drawn the functions draw, one after another; references aren't counted.
    KRYS_NODISCARD IntOutsets Outsets() const noexcept;
  };
}

namespace krys::web::style
{
  // MARK: - Platform

  /// @brief The filter functions @p filter applies, its shadows' colours resolved in @p style; none when it
  /// refers to an SVG filter, which only painting applies.
  KRYS_NODISCARD Maybe<List<krys::FilterFunction>> ToFilterFunctions(const css::computed::Filter &filter,
                                                                     const RenderStyle &style) noexcept;

  // MARK: - Conversion

  template <>
  struct ToCSS<css::computed::FilterValue>
  {
    KRYS_NODISCARD css::specified::FilterData operator()(const css::computed::FilterValue &,
                                                         const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::FilterData>
  {
    KRYS_NODISCARD css::computed::FilterValue operator()(const css::specified::FilterData &,
                                                         const BuilderState &) noexcept;
  };

  template <>
  struct ToCSS<css::computed::Filter>
  {
    KRYS_NODISCARD css::specified::Filter operator()(const css::computed::Filter &,
                                                     const RenderStyle &) noexcept;
  };

  template <>
  struct ToStyle<css::specified::Filter>
  {
    KRYS_NODISCARD css::computed::Filter operator()(const css::specified::Filter &,
                                                    const BuilderState &) noexcept;
  };

  template <>
  struct CSSValueConversion<css::computed::Filter>
  {
    KRYS_NODISCARD css::computed::Filter operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::Filter>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::Filter &) noexcept;
  };

  // MARK: - Serialization

  template <>
  struct Serialiser<css::computed::Filter>
  {
    void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                    const css::computed::Filter &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::Filter>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::Filter &, const css::computed::Filter &,
                                        CompositeOperation) noexcept;

    KRYS_NODISCARD static constexpr bool
      RequiresInterpolationForAccumulativeIteration(const css::computed::Filter &,
                                                    const css::computed::Filter &) noexcept
    {
      return true;
    }

    KRYS_NODISCARD static css::computed::Filter
      Blend(const css::computed::Filter &, const css::computed::Filter &, const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::Filter)
