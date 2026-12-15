/*
 * Copyright (C) 2008-2021 Apple Inc. All rights reserved.
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Markable.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Color/ColorDescriptors.hpp"
#include "Krystal.Web/Css/Color/Specified/Types/KeywordColor.hpp"
#include "Krystal.Web/Css/Color/Specified/Types/ResolvedColor.hpp"
#include "Krystal.Web/Css/Values/Traits/CollectDependencies.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/Shape.hpp"

namespace krys::web::css::specified
{
  // The following color kinds are forward declared and stored in UniquePtrs to
  // avoid unnecessarily growing the size of Color for the uncommon cases.
  struct ColorMix;
  struct ContrastColor;
  struct LightDarkColor;

  template <typename Descriptor>
  struct AbsoluteColor;

  template <typename Descriptor>
  struct RelativeColor;

  /// @brief A specified CSS `<color>`.
  /// @grammar <color> = <color-base> | currentColor | <system-color> | <contrast-color()> | <device-cmyk()> | <light-dark-color>
  /// @see https://drafts.csswg.org/css-color-5/#typedef-color
  // FIXME: Take device-cmyk(), alpha(), and color() with a custom color space (and @color-profile); and
  // css-color-hdr-1's ictcp(), jzazbz(), jzczhz(), hdr-color(), and rec2100-pq, rec2100-hlg and
  // rec2100-linear in color().
  class Color
  {
    friend struct krys::MarkableTraits<Color>;

    struct EmptyToken
    {
      KRYS_NODISCARD constexpr bool operator==(const EmptyToken &) const noexcept = default;
    };

    // FIXME: Replace Variant with a generic CompactPointerVariant type.
    using ColorKind = Variant<
      // EmptyToken is a special value used by Markable to represent empty state.
      EmptyToken, ResolvedColor, KeywordColor, UniquePtr<ColorMix>, UniquePtr<ContrastColor>,
      UniquePtr<LightDarkColor>, UniquePtr<AbsoluteColor<RGBFunctionLegacy<Number<>>>>,
      UniquePtr<AbsoluteColor<RGBFunctionLegacy<Percentage<>>>>,
      UniquePtr<AbsoluteColor<RGBFunctionModernAbsolute>>, UniquePtr<AbsoluteColor<HSLFunctionLegacy>>,
      UniquePtr<AbsoluteColor<HSLFunctionModern>>, UniquePtr<AbsoluteColor<HWBFunction>>,
      UniquePtr<AbsoluteColor<LabFunction>>, UniquePtr<AbsoluteColor<LCHFunction>>,
      UniquePtr<AbsoluteColor<OKLabFunction>>, UniquePtr<AbsoluteColor<OKLCHFunction>>,
      UniquePtr<AbsoluteColor<ColorRGBFunction<ExtendedA98RGB<float>>>>,
      UniquePtr<AbsoluteColor<ColorRGBFunction<ExtendedDisplayP3<float>>>>,
      UniquePtr<AbsoluteColor<ColorRGBFunction<ExtendedLinearDisplayP3<float>>>>,
      UniquePtr<AbsoluteColor<ColorRGBFunction<ExtendedProPhotoRGB<float>>>>,
      UniquePtr<AbsoluteColor<ColorRGBFunction<ExtendedRec2020<float>>>>,
      UniquePtr<AbsoluteColor<ColorRGBFunction<ExtendedSRGBA<float>>>>,
      UniquePtr<AbsoluteColor<ColorRGBFunction<ExtendedLinearSRGBA<float>>>>,
      UniquePtr<AbsoluteColor<ColorXYZFunction<XYZA<float, WhitePoint::D50>>>>,
      UniquePtr<AbsoluteColor<ColorXYZFunction<XYZA<float, WhitePoint::D65>>>>,
      UniquePtr<RelativeColor<RGBFunctionModernRelative>>, UniquePtr<RelativeColor<HSLFunctionModern>>,
      UniquePtr<RelativeColor<HWBFunction>>, UniquePtr<RelativeColor<LabFunction>>,
      UniquePtr<RelativeColor<LCHFunction>>, UniquePtr<RelativeColor<OKLabFunction>>,
      UniquePtr<RelativeColor<OKLCHFunction>>,
      UniquePtr<RelativeColor<ColorRGBFunction<ExtendedA98RGB<float>>>>,
      UniquePtr<RelativeColor<ColorRGBFunction<ExtendedDisplayP3<float>>>>,
      UniquePtr<RelativeColor<ColorRGBFunction<ExtendedLinearDisplayP3<float>>>>,
      UniquePtr<RelativeColor<ColorRGBFunction<ExtendedProPhotoRGB<float>>>>,
      UniquePtr<RelativeColor<ColorRGBFunction<ExtendedRec2020<float>>>>,
      UniquePtr<RelativeColor<ColorRGBFunction<ExtendedSRGBA<float>>>>,
      UniquePtr<RelativeColor<ColorRGBFunction<ExtendedLinearSRGBA<float>>>>,
      UniquePtr<RelativeColor<ColorXYZFunction<XYZA<float, WhitePoint::D50>>>>,
      UniquePtr<RelativeColor<ColorXYZFunction<XYZA<float, WhitePoint::D65>>>>>;

  private:
    // The indirect alternatives are never null.
    ColorKind _value;

    explicit Color(EmptyToken) noexcept;

    explicit Color(ColorKind &&kind) noexcept;

  public:
    explicit Color(ResolvedColor &&color) noexcept;

    explicit Color(KeywordColor &&color) noexcept;

    explicit Color(ColorMix &&color) noexcept;

    explicit Color(ContrastColor &&color) noexcept;

    explicit Color(LightDarkColor &&color) noexcept;

    explicit Color(AbsoluteColor<RGBFunctionLegacy<Number<>>> &&color) noexcept;

    explicit Color(AbsoluteColor<RGBFunctionLegacy<Percentage<>>> &&color) noexcept;

    explicit Color(AbsoluteColor<RGBFunctionModernAbsolute> &&color) noexcept;

    explicit Color(AbsoluteColor<HSLFunctionLegacy> &&color) noexcept;

    explicit Color(AbsoluteColor<HSLFunctionModern> &&color) noexcept;

    explicit Color(AbsoluteColor<HWBFunction> &&color) noexcept;

    explicit Color(AbsoluteColor<LabFunction> &&color) noexcept;

    explicit Color(AbsoluteColor<LCHFunction> &&color) noexcept;

    explicit Color(AbsoluteColor<OKLabFunction> &&color) noexcept;

    explicit Color(AbsoluteColor<OKLCHFunction> &&color) noexcept;

    explicit Color(AbsoluteColor<ColorRGBFunction<ExtendedA98RGB<float>>> &&color) noexcept;

    explicit Color(AbsoluteColor<ColorRGBFunction<ExtendedDisplayP3<float>>> &&color) noexcept;

    explicit Color(AbsoluteColor<ColorRGBFunction<ExtendedLinearDisplayP3<float>>> &&color) noexcept;

    explicit Color(AbsoluteColor<ColorRGBFunction<ExtendedProPhotoRGB<float>>> &&color) noexcept;

    explicit Color(AbsoluteColor<ColorRGBFunction<ExtendedRec2020<float>>> &&color) noexcept;

    explicit Color(AbsoluteColor<ColorRGBFunction<ExtendedSRGBA<float>>> &&color) noexcept;

    explicit Color(AbsoluteColor<ColorRGBFunction<ExtendedLinearSRGBA<float>>> &&color) noexcept;

    explicit Color(AbsoluteColor<ColorXYZFunction<XYZA<float, WhitePoint::D50>>> &&color) noexcept;

    explicit Color(AbsoluteColor<ColorXYZFunction<XYZA<float, WhitePoint::D65>>> &&color) noexcept;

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

    KRYS_NODISCARD bool IsResolved() const noexcept;

    KRYS_NODISCARD Maybe<ResolvedColor> Resolved() const noexcept;

    KRYS_NODISCARD bool IsKeyword() const noexcept;

    KRYS_NODISCARD Maybe<KeywordColor> Keyword() const noexcept;

    /// @brief Return an absolute color if possible, otherwise an invalid color.
    /// @see https://drafts.csswg.org/css-color-5/#absolute-color
    KRYS_NODISCARD Colour GetAbsoluteColor() const noexcept;

    /// @brief This helper allows us to treat all the alternatives in ColorKind
    /// as const references, pretending the UniquePtrs don't exist.
    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const;

  private:
    template <typename T>
    KRYS_NODISCARD static ColorKind CreateIndirectColor(T color) noexcept;

    KRYS_NODISCARD static ColorKind Copy(const ColorKind &other) noexcept;
  };

  KRYS_NODISCARD Colour CreateColor(const Color &value, PlatformColorResolutionState &state) noexcept;

  KRYS_NODISCARD bool ContainsCurrentColor(const Color &value) noexcept;

  KRYS_NODISCARD bool ContainsColorSchemeDependentColor(const Color &value) noexcept;

  template <typename... F>
  decltype(auto) Color::SwitchOn(F &&...f) const
  {
    auto visitor = CreateVisitor(std::forward<F>(f)...);
    using ResultType = decltype(visitor(std::declval<KeywordColor>()));

    return krys::SwitchOn(
      _value, [&](const EmptyToken &) -> ResultType { krys_unreachable(); },
      [&]<typename T>(const T &color) -> ResultType { return visitor(color); },
      [&]<typename T>(const UniquePtr<T> &color) -> ResultType { return visitor(*color); });
  }
}

namespace krys::web::css::traits
{
  /// @brief As the kind of color it holds.
  template <>
  struct Shape<specified::Color> : VariantShape
  {
  };

  template <>
  struct Parse<specified::Color>
  {
    KRYS_NODISCARD Maybe<specified::Color> operator()(TokenRange &, PropertyParserState &,
                                                      const NumberParsingOptions &) noexcept;
  };

  template <>
  struct Serialise<specified::Color>
  {
    void operator()(StringBuilder &builder, const specified::Color &value) noexcept;
  };

  template <>
  struct CollectDependencies<specified::Color>
  {
    void operator()(ComputedStyleDependencies &dependencies, const specified::Color &value) noexcept;
  };
}

namespace krys
{
  template <>
  struct MarkableTraits<web::css::specified::Color>
  {
    KRYS_NODISCARD static bool IsEmptyValue(const web::css::specified::Color &color) noexcept
    {
      return std::holds_alternative<web::css::specified::Color::EmptyToken>(color._value);
    }

    KRYS_NODISCARD static web::css::specified::Color EmptyValue() noexcept
    {
      return web::css::specified::Color(web::css::specified::Color::EmptyToken());
    }
  };
}
