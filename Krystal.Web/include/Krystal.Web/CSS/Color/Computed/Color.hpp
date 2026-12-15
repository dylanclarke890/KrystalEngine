/*
 * Copyright (C) 2013 Google Inc. All rights reserved.
 * Copyright (C) 2016-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Color/ColorDescriptors.hpp"
#include "Krystal.Web/CSS/Color/ColorOptions.hpp"
#include "Krystal.Web/CSS/Color/ColorType.hpp"
#include "Krystal.Web/CSS/Color/Computed/CurrentColor.hpp"
#include "Krystal.Web/CSS/Color/Computed/ResolvedColor.hpp"
#include "Krystal.Web/CSS/Color/Specified/Color.hpp"
#include "Krystal.Web/CSS/Values/Identifiers/String.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToSpecified.hpp"

namespace krys::web::css::lerp
{
  struct Context;
}

namespace krys::web::css
{
  class ComputedStyle;
  class StyleBuilderState;
  class ToLengthConversionData;
}

namespace krys::web
{
  class Document;
}

namespace krys::web::css
{
  struct ColorResolutionState;
}

namespace krys::web::css::computed
{
  // The following style color kinds are forward declared and stored in
  // UniquePtrs to avoid unnecessarily growing the size of Color for the
  // uncommon case of un-resolvability due to currentColor.
  struct ColorMix;
  struct ContrastColor;

  template <typename Descriptor>
  struct RelativeColor;

  /// @brief A computed `<color>`: a resolved colour, or one that depends on `currentcolor` and is resolved at
  /// use time.
  struct Color
  {
  private:
    friend struct krys::MarkableTraits<Color>;

    struct EmptyToken
    {
      KRYS_NODISCARD constexpr bool operator==(const EmptyToken &) const noexcept = default;
    };

    // FIXME: Replace Variant with a generic CompactPointerVariant type.
    using ColorKind =
      Variant<EmptyToken, ResolvedColor, CurrentColor, UniquePtr<ColorMix>, UniquePtr<ContrastColor>,
              UniquePtr<RelativeColor<RGBFunctionModernRelative>>,
              UniquePtr<RelativeColor<HSLFunctionModern>>, UniquePtr<RelativeColor<HWBFunction>>,
              UniquePtr<RelativeColor<LabFunction>>, UniquePtr<RelativeColor<LCHFunction>>,
              UniquePtr<RelativeColor<OKLabFunction>>, UniquePtr<RelativeColor<OKLCHFunction>>,
              UniquePtr<RelativeColor<ColorRGBFunction<ExtendedA98RGB<float>>>>,
              UniquePtr<RelativeColor<ColorRGBFunction<ExtendedDisplayP3<float>>>>,
              UniquePtr<RelativeColor<ColorRGBFunction<ExtendedLinearDisplayP3<float>>>>,
              UniquePtr<RelativeColor<ColorRGBFunction<ExtendedProPhotoRGB<float>>>>,
              UniquePtr<RelativeColor<ColorRGBFunction<ExtendedRec2020<float>>>>,
              UniquePtr<RelativeColor<ColorRGBFunction<ExtendedSRGBA<float>>>>,
              UniquePtr<RelativeColor<ColorRGBFunction<ExtendedLinearSRGBA<float>>>>,
              UniquePtr<RelativeColor<ColorXYZFunction<XYZA<float, WhitePoint::D50>>>>,
              UniquePtr<RelativeColor<ColorXYZFunction<XYZA<float, WhitePoint::D65>>>>>;

    // The indirect alternatives are never null, except after a move.
    ColorKind _value;

    explicit Color(EmptyToken) noexcept;

    explicit Color(ColorKind &&kind) noexcept;

  public:
    // The default constructor initializes to css::computed::CurrentColor to preserve old behavior,
    // we might want to remove it entirely at some point.
    Color() noexcept;

    Color(keywords::Currentcolor) noexcept;

    // Convenience constructors that create css::computed::ResolvedColor.
    Color(Colour color) noexcept;

    Color(SRGBA<uint8> color) noexcept;

    Color(keywords::Transparent) noexcept;

    Color(keywords::Black) noexcept;

    Color(keywords::White) noexcept;

    Color(ResolvedColor &&color) noexcept;

    Color(CurrentColor &&color) noexcept;

    explicit Color(ColorMix &&color) noexcept;

    explicit Color(ContrastColor &&color) noexcept;

    explicit Color(RelativeColor<RGBFunctionModernRelative> &&color) noexcept;

    explicit Color(RelativeColor<HSLFunctionModern> &&color) noexcept;

    explicit Color(RelativeColor<HWBFunction> &&color) noexcept;

    explicit Color(RelativeColor<LabFunction> &&color) noexcept;

    explicit Color(RelativeColor<LCHFunction> &&color) noexcept;

    explicit Color(RelativeColor<OKLabFunction> &&color) noexcept;

    explicit Color(RelativeColor<OKLCHFunction> &&color) noexcept;

    explicit Color(RelativeColor<ColorRGBFunction<ExtendedA98RGB<float>>> &&color) noexcept;

    explicit Color(RelativeColor<ColorRGBFunction<ExtendedDisplayP3<float>>> &&color) noexcept;

    explicit Color(RelativeColor<ColorRGBFunction<ExtendedLinearDisplayP3<float>>> &&color) noexcept;

    explicit Color(RelativeColor<ColorRGBFunction<ExtendedProPhotoRGB<float>>> &&color) noexcept;

    explicit Color(RelativeColor<ColorRGBFunction<ExtendedRec2020<float>>> &&color) noexcept;

    explicit Color(RelativeColor<ColorRGBFunction<ExtendedSRGBA<float>>> &&color) noexcept;

    explicit Color(RelativeColor<ColorRGBFunction<ExtendedLinearSRGBA<float>>> &&color) noexcept;

    explicit Color(RelativeColor<ColorXYZFunction<XYZA<float, WhitePoint::D50>>> &&color) noexcept;

    explicit Color(RelativeColor<ColorXYZFunction<XYZA<float, WhitePoint::D65>>> &&color) noexcept;

    Color(const Color &other) noexcept;

    Color &operator=(const Color &other) noexcept;

    Color(Color &&) noexcept;

    Color &operator=(Color &&) noexcept;

    ~Color() noexcept;

    KRYS_NODISCARD bool operator==(const Color &other) const noexcept;

    KRYS_NODISCARD static const Color &GetCurrentColor() noexcept;

    KRYS_NODISCARD bool ContainsCurrentColor() const noexcept;

    KRYS_NODISCARD bool IsCurrentColor() const noexcept;

    KRYS_NODISCARD bool IsColorMix() const noexcept;

    KRYS_NODISCARD bool IsContrastColor() const noexcept;

    KRYS_NODISCARD bool IsRelativeColor() const noexcept;

    KRYS_NODISCARD bool IsResolvedColor() const noexcept;

    /// @attention The colour must be a resolved colour (`IsResolvedColor()`).
    KRYS_NODISCARD const Colour &GetResolvedColor() const noexcept;

    KRYS_NODISCARD Colour ResolveColor(const Colour &currentColor) const noexcept;

    /// @brief This helper allows us to treat all the alternatives in ColorKind
    /// as const references, pretending the UniquePtrs don't exist.
    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const;

  private:
    template <typename T>
    KRYS_NODISCARD static ColorKind CreateIndirectColor(T color) noexcept;

    KRYS_NODISCARD static ColorKind Copy(const ColorKind &other) noexcept;
  };

  KRYS_NODISCARD Colour ResolveColor(const Color &value, const Colour &currentColor) noexcept;

  KRYS_NODISCARD bool ContainsCurrentColor(const Color &value) noexcept;

  void SerialisationForCSSTokenization(StringBuilder &builder, const Color &value) noexcept;

  KRYS_NODISCARD CSSOMString SerialisationForCSSTokenization(const Color &value) noexcept;

  // MARK: - Color Implementation

  template <typename... F>
  decltype(auto) Color::SwitchOn(F &&...f) const
  {
    auto visitor = CreateVisitor(std::forward<F>(f)...);
    using ResultType = decltype(visitor(std::declval<ResolvedColor>()));

    return krys::SwitchOn(
      _value, [&](const EmptyToken &) -> ResultType { krys_unreachable(); },
      [&](const ResolvedColor &resolvedColor) -> ResultType { return visitor(resolvedColor); },
      [&](const CurrentColor &currentColor) -> ResultType { return visitor(currentColor); },
      [&]<typename T>(const UniquePtr<T> &color) -> ResultType { return visitor(*color); });
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToSpecified<specified::Color>
  {
    KRYS_NODISCARD specified::Color operator()(const computed::Color &, const ComputedStyle &) noexcept;
  };

  template <>
  struct ToComputed<computed::Color>
  {
    KRYS_NODISCARD computed::Color operator()(const specified::Color &, const StyleBuilderState &) noexcept;
  };

  template <>
  struct Serialise<computed::Color>
  {
    void operator()(StringBuilder &builder, const computed::Color &value,
                    const ComputedStyle &style) noexcept;
  };

  template <>
  struct Blend<computed::Color>
  {
    KRYS_NODISCARD static bool Equals(const computed::Color &a, const computed::Color &b,
                                      const lerp::Context &context) noexcept;

    KRYS_NODISCARD static bool CanBlend(const computed::Color &a, const computed::Color &b) noexcept;

    KRYS_NODISCARD static constexpr bool
      RequiresInterpolationForAccumulativeIteration(const computed::Color &, const computed::Color &) noexcept
    {
      return true;
    }

    KRYS_NODISCARD computed::Color operator()(const computed::Color &a, const computed::Color &b,
                                              const lerp::Context &context) noexcept;
  };
}

namespace krys::web::css
{
  KRYS_NODISCARD computed::Color ToComputedColor(const specified::Color &value,
                                                 ColorResolutionState &state) noexcept;

  KRYS_NODISCARD computed::Color ToComputedColor(const specified::Color &value, Ref<const Document> document,
                                                 const ComputedStyle &style,
                                                 const ToLengthConversionData &conversionData) noexcept;

  KRYS_NODISCARD computed::Color ToComputedColor(const specified::Color &value,
                                                 const StyleBuilderState &builderState) noexcept;
}

namespace krys
{
  template <>
  struct MarkableTraits<web::css::computed::Color>
  {
    KRYS_NODISCARD static bool IsEmptyValue(const web::css::computed::Color &color) noexcept
    {
      return std::holds_alternative<web::css::computed::Color::EmptyToken>(color._value);
    }

    KRYS_NODISCARD static web::css::computed::Color EmptyValue() noexcept
    {
      return web::css::computed::Color(web::css::computed::Color::EmptyToken());
    }
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::Color> : VariantShape
  {
  };
}

namespace krys::web::css::computed
{
  /// @brief The initial `color`: `CanvasText`, which is black in the light colour scheme every style starts
  /// in.
  KRYS_NODISCARD inline Colour InitialColor() noexcept
  {
    return Colour::black;
  }
}
