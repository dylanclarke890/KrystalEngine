/*
 * Copyright (C) 2015 Google Inc. All rights reserved.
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

#include "Krystal.Web/Css/Modules/Color/Computed/Color.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorResolutionState.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/AbsoluteColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/ColorLayers.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/ColorMix.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/ContrastColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/HexColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/KeywordColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/LightDarkColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Computed/RelativeColor.hpp"
#include "Krystal.Web/Css/Modules/Color/Specified/KeywordColor.hpp"
#include "Krystal.Web/Css/Modules/Selectors/SelectorCheckerTestFunctions.hpp"
#include "Krystal.Web/Css/Values/ColorValue.hpp"
#include "Krystal.Web/Css/Values/ValuePool.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

namespace krys::web::css::computed
{
  Color::Color(ColorKind &&kind) noexcept : _value {krys::move(kind)}
  {
  }

  Color::Color(EmptyToken token) noexcept : _value {token}
  {
  }

  Color::Color() noexcept : _value {CurrentColor {}}
  {
  }

  Color::Color(css::keywords::Currentcolor) noexcept : _value {CurrentColor {}}
  {
  }

  Color::Color(Colour color) noexcept : _value {ResolvedColor {krys::move(color)}}
  {
  }

  Color::Color(SRGBA<uint8> color) noexcept : _value {ResolvedColor {Colour {color}}}
  {
  }

  Color::Color(css::keywords::Transparent) noexcept : _value {ResolvedColor {Colour::transparentBlack}}
  {
  }

  Color::Color(css::keywords::Black) noexcept : _value {ResolvedColor {Colour::black}}
  {
  }

  Color::Color(css::keywords::White) noexcept : _value {ResolvedColor {Colour::white}}
  {
  }

  Color::Color(ResolvedColor &&color) noexcept : _value {krys::move(color)}
  {
  }

  Color::Color(CurrentColor &&color) noexcept : _value {krys::move(color)}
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

  Color::Color(RelativeColor<css::RGBFunctionModernRelative> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::HSLFunctionModern> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::HWBFunction> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::LabFunction> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::LCHFunction> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::OKLabFunction> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::OKLCHFunction> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::ColorRGBFunction<ExtendedA98RGB<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::ColorRGBFunction<ExtendedDisplayP3<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::ColorRGBFunction<ExtendedLinearDisplayP3<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::ColorRGBFunction<ExtendedProPhotoRGB<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::ColorRGBFunction<ExtendedRec2020<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::ColorRGBFunction<ExtendedSRGBA<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::ColorRGBFunction<ExtendedLinearSRGBA<float>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::ColorXYZFunction<XYZA<float, WhitePoint::D50>>> &&color) noexcept
      : _value {CreateIndirectColor(krys::move(color))}
  {
  }

  Color::Color(RelativeColor<css::ColorXYZFunction<XYZA<float, WhitePoint::D65>>> &&color) noexcept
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

  const Color &Color::GetCurrentColor() noexcept
  {
    static NeverDestroyed<Color> color {CurrentColor {}};
    return *color;
  }

  Color::ColorKind Color::Copy(const ColorKind &other) noexcept
  {
    return krys::SwitchOn(
      other, []<typename T>(const T &color) -> ColorKind { return color; },
      []<typename T>(const UniquePtr<T> &color) -> ColorKind { return CreateUnique<T>(*color); });
  }

  Colour Color::ResolveColor(const Colour &currentColor) const noexcept
  {
    return SwitchOn([&](const auto &kind) { return css::computed::ResolveColor(kind, currentColor); });
  }

  bool Color::ContainsCurrentColor() const noexcept
  {
    return SwitchOn([](const auto &kind) { return css::computed::ContainsCurrentColor(kind); });
  }

  bool Color::IsCurrentColor() const noexcept
  {
    return std::holds_alternative<CurrentColor>(_value);
  }

  bool Color::IsColorMix() const noexcept
  {
    return std::holds_alternative<UniquePtr<ColorMix>>(_value);
  }

  bool Color::IsContrastColor() const noexcept
  {
    return std::holds_alternative<UniquePtr<ContrastColor>>(_value);
  }

  bool Color::IsRelativeColor() const noexcept
  {
    return krys::SwitchOn(
      _value, []<typename D>(const UniquePtr<RelativeColor<D>> &) { return true; },
      [](const auto &) { return false; });
  }

  bool Color::IsResolvedColor() const noexcept
  {
    return std::holds_alternative<ResolvedColor>(_value);
  }

  const Colour &Color::GetResolvedColor() const noexcept
  {
    krys_debug_assert(IsResolvedColor());
    return std::get<ResolvedColor>(_value).Value;
  }

  template <typename T>
  Color::ColorKind Color::CreateIndirectColor(T color) noexcept
  {
    return {CreateUnique<decay_t<T>>(krys::move(color))};
  }

  Colour ResolveColor(const Color &value, const Colour &currentColor) noexcept
  {
    return value.ResolveColor(currentColor);
  }

  bool ContainsCurrentColor(const Color &value) noexcept
  {
    return value.ContainsCurrentColor();
  }

  // MARK: - Serialisation

  CSSOMString SerialisationForCSSTokenization(const css::SerialisationContext &context,
                                              const Color &value) noexcept
  {
    return krys::SwitchOn(value, [&](const auto &kind)
                          { return css::computed::SerialisationForCSSTokenization(context, kind); });
  }

  void SerialisationForCSSTokenization(StringBuilder &builder, const css::SerialisationContext &context,
                                       const Color &value) noexcept
  {
    krys::SwitchOn(value, [&](const auto &kind)
                   { css::computed::SerialisationForCSSTokenization(builder, context, kind); });
  }
}

namespace krys::web::style
{
  void Serialiser<css::computed::Color>::operator()(StringBuilder &builder, const css::SerialisationContext &,
                                                    const RenderStyle &style,
                                                    const css::computed::Color &value) noexcept
  {
    // NOTE: The specialization of style::Serialiser is used for computed value serialization, so the resolved
    // "used" value is used.
    builder.Append(SerialisationForCss(style.ColorResolvingCurrentColor(value)));
  }

  // MARK: - Conversion

  css::computed::Color ToStyleColor(const css::specified::Color &value, ColorResolutionState &state) noexcept
  {
    return krys::SwitchOn(value, [&](const auto &color) { return ToStyleColor(color, state); });
  }

  css::computed::Color ToStyleColor(const css::specified::Color &value, Ref<const Document> document,
                                    const RenderStyle &style,
                                    const css::ToLengthConversionData &conversionData) noexcept
  {
    auto resolutionState = ColorResolutionState {
      .Document = krys::move(document),
      .Style = style,
      .ConversionData = conversionData,
    };
    return ToStyleColor(value, resolutionState);
  }

  css::computed::Color ToStyleColor(const css::specified::Color &value,
                                    const BuilderState &builderState) noexcept
  {
    return ToStyleColor(value, ShareRef(builderState.GetDocument()), builderState.Style(),
                        builderState.CssToLengthConversionData());
  }

  css::specified::Color ToCSS<css::computed::Color>::operator()(const css::computed::Color &value,
                                                                const RenderStyle &style) noexcept
  {
    return css::specified::Color {css::specified::ResolvedColor {style.ColorResolvingCurrentColor(value)}};
  }

  css::computed::Color ToStyle<css::specified::Color>::operator()(const css::specified::Color &value,
                                                                  const BuilderState &builderState) noexcept
  {
    return ToStyleColor(value, builderState);
  }

  css::computed::Color CSSValueConversion<css::computed::Color>::operator()(BuilderState &builderState,
                                                                            const css::Value &value) noexcept
  {
    if (auto *color = DynamicDowncast<css::ColorValue>(value))
    {
      return ConvertToStyle(color->GetColor(), builderState);
    }

    if (css::specified::IsColorKeyword(value.ValueId()))
    {
      return ConvertToStyle(css::specified::Color {css::specified::KeywordColor {value.ValueId()}},
                            builderState);
    }

    builderState.SetCurrentPropertyInvalidAtComputedValueTime();
    return css::computed::Color {Colour {}};
  }

  Ref<css::Value>
    CSSValueCreation<css::computed::Color>::operator()(css::ValuePool &pool, const RenderStyle &style,
                                                       const css::computed::Color &value) noexcept
  {
    return pool.CreateColorValue(style.ColorResolvingCurrentColor(value));
  }

  // MARK: - Blending

  bool Blending<css::computed::Color>::Equals(const css::computed::Color &a, const css::computed::Color &b,
                                              const RenderStyle &aStyle, const RenderStyle &bStyle) noexcept
  {
    if (a.IsCurrentColor() && b.IsCurrentColor())
    {
      return true;
    }
    if (a.IsResolvedColor() && b.IsResolvedColor())
    {
      return a.GetResolvedColor() == b.GetResolvedColor();
    }
    return aStyle.ColorResolvingCurrentColor(a) == bStyle.ColorResolvingCurrentColor(b);
  }

  bool Blending<css::computed::Color>::CanBlend(const css::computed::Color &a,
                                                const css::computed::Color &b) noexcept
  {
    // We don't animate on currentcolor-only transition.
    // https://github.com/WebKit/WebKit/blob/main/LayoutTests/imported/w3c/web-platform-tests/css/css-transitions/currentcolor-animation-001.html#L27
    return !(a.IsCurrentColor() && b.IsCurrentColor());
  }

  css::computed::Color Blending<css::computed::Color>::Blend(const css::computed::Color &a,
                                                             const css::computed::Color &b,
                                                             const RenderStyle &aStyle,
                                                             const RenderStyle &bStyle,
                                                             const BlendingContext &context) noexcept
  {
    return web::Blend(aStyle.ColorResolvingCurrentColor(a), bStyle.ColorResolvingCurrentColor(b), context);
  }
}
