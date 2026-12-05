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

#include "Krystal.Web/Css/Modules/Color/Specified/Color.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/AbsoluteColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorLayers.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ColorMix.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/ContrastColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/LightDarkColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/RelativeColor.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"

namespace krys::web::css::specified
{
  Color::Color(ColorKind &&kind) noexcept : _value {krys::move(kind)}
  {
  }

  Color::Color(EmptyToken token) noexcept : _value {token}
  {
  }

  Color::Color(ResolvedColor &&color) noexcept : _value {krys::move(color)}
  {
  }

  Color::Color(KeywordColor &&color) noexcept : _value {krys::move(color)}
  {
  }

  Color::Color(HexColor &&color) noexcept : _value {krys::move(color)}
  {
  }

  Color::Color(ColorLayers &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(ColorMix &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(ContrastColor &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(LightDarkColor &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<RGBFunctionLegacy<Number<>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<RGBFunctionLegacy<Percentage<>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<RGBFunctionModernAbsolute> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<HSLFunctionLegacy> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<HSLFunctionModern> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<HWBFunction> &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<LabFunction> &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<LCHFunction> &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<OKLabFunction> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<OKLCHFunction> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<ColorRGBFunction<ExtendedA98RGB<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<ColorRGBFunction<ExtendedDisplayP3<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<ColorRGBFunction<ExtendedLinearDisplayP3<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<ColorRGBFunction<ExtendedProPhotoRGB<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<ColorRGBFunction<ExtendedRec2020<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<ColorRGBFunction<ExtendedSRGBA<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<ColorRGBFunction<ExtendedLinearSRGBA<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<ColorXYZFunction<XYZA<float, WhitePoint::D50>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(AbsoluteColor<ColorXYZFunction<XYZA<float, WhitePoint::D65>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<RGBFunctionModernRelative> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<HSLFunctionModern> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<HWBFunction> &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<LabFunction> &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<LCHFunction> &&color) noexcept : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<OKLabFunction> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<OKLCHFunction> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<ColorRGBFunction<ExtendedA98RGB<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<ColorRGBFunction<ExtendedDisplayP3<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<ColorRGBFunction<ExtendedLinearDisplayP3<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<ColorRGBFunction<ExtendedProPhotoRGB<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<ColorRGBFunction<ExtendedRec2020<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<ColorRGBFunction<ExtendedSRGBA<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<ColorRGBFunction<ExtendedLinearSRGBA<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<ColorXYZFunction<XYZA<float, WhitePoint::D50>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<ColorXYZFunction<XYZA<float, WhitePoint::D65>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(const Color &other) noexcept : _value {Copy(other._value)}
  {
  }

  Color &Color::operator=(const Color &other) noexcept
  {
    _value = Copy(other._value);
    return *this;
  }

  Color::Color(Color &&) noexcept = default;

  Color &Color::operator=(Color &&) noexcept = default;

  Color::~Color() noexcept = default;

  bool Color::operator==(const Color &other) const noexcept
  {
    if (_value.index() != other._value.index())
    {
      return false;
    }

    return krys::SwitchOn(
      _value, [&](const EmptyToken &) { return true; },
      [&]<typename T>(const T &color) { return color == std::get<T>(other._value); },
      [&]<typename T>(const UniquePtr<T> &color) { return *color == *std::get<UniquePtr<T>>(other._value); });
  }

  bool Color::IsResolved() const noexcept
  {
    return std::holds_alternative<ResolvedColor>(_value);
  }

  Maybe<ResolvedColor> Color::Resolved() const noexcept
  {
    if (IsResolved())
    {
      return std::get<ResolvedColor>(_value);
    }
    return null;
  }

  bool Color::IsKeyword() const noexcept
  {
    return std::holds_alternative<KeywordColor>(_value);
  }

  Maybe<KeywordColor> Color::Keyword() const noexcept
  {
    if (IsKeyword())
    {
      return std::get<KeywordColor>(_value);
    }
    return null;
  }

  bool Color::IsHex() const noexcept
  {
    return std::holds_alternative<HexColor>(_value);
  }

  Maybe<HexColor> Color::Hex() const noexcept
  {
    if (IsHex())
    {
      return std::get<HexColor>(_value);
    }
    return null;
  }

  Colour Color::GetAbsoluteColor() const noexcept
  {
    return SwitchOn([](const ResolvedColor &resolved) -> Colour { return resolved.Value; },
                    [](const KeywordColor &keyword) -> Colour
                    {
                      if (IsAbsoluteColorKeyword(keyword.Value))
                      {
                        return ColorFromAbsoluteKeyword(keyword.Value);
                      }
                      return {};
                    },
                    [](const HexColor &hex) -> Colour { return Colour {hex.Value}; },
                    [](const auto &) -> Colour { return {}; });
  }

  Color::ColorKind Color::Copy(const ColorKind &other) noexcept
  {
    return krys::SwitchOn(
      other, []<typename T>(const T &color) -> ColorKind { return color; },
      []<typename T>(const UniquePtr<T> &color) -> ColorKind { return CreateUnique<T>(*color); });
  }

  template <typename T>
  Color::ColorKind Color::CreateIndirectColor(T color) noexcept
  {
    return {CreateUnique<decay_t<T>>(krys::move(color))};
  }

  Colour CreateColor(const Color &value, PlatformColorResolutionState &state) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &color) { return css::specified::CreateColor(color, state); });
  }

  bool ContainsCurrentColor(const Color &value) noexcept
  {
    return krys::SwitchOn(value,
                          [&](const auto &color) { return css::specified::ContainsCurrentColor(color); });
  }

  bool ContainsColorSchemeDependentColor(const Color &value) noexcept
  {
    return krys::SwitchOn(value, [&](const auto &color)
                          { return css::specified::ContainsColorSchemeDependentColor(color); });
  }
}

namespace krys::web::css
{
  void Serialiser<specified::Color>::operator()(StringBuilder &builder, const SerialisationContext &context,
                                                const specified::Color &value) noexcept
  {
    krys::SwitchOn(value, [&](const auto &color) { Serialise(builder, context, color); });
  }

  void
    ComputedStyleDependenciesCollector<specified::Color>::operator()(ComputedStyleDependencies &dependencies,
                                                                     const specified::Color &value) noexcept
  {
    krys::SwitchOn(value, [&](const auto &color) { CollectComputedStyleDependencies(dependencies, color); });
  }

  IterationStatus ValueChildrenVisitor<specified::Color>::operator()(
    KRYS_NOESCAPE const Func<IterationStatus(Value &)> &func, const specified::Color &value) noexcept
  {
    return krys::SwitchOn(value, [&](const auto &color) { return VisitValueChildren(func, color); });
  }
}
