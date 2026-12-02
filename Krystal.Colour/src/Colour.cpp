/*
 * Copyright (C) 2003-2021 Apple Inc. All rights reserved.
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

#include "Krystal.Colour/Colour.hpp"
#include <algorithm>

namespace krys
{
  constexpr static auto lightenedBlack = SRGBA<uint8> {84, 84, 84};
  constexpr static auto darkenedWhite = SRGBA<uint8> {171, 171, 171};

  Colour Colour::Lightened() const noexcept
  {
    // Hardcode this common case for speed.
    if (IsInline() && AsInline() == black)
    {
      return lightenedBlack;
    }

    auto [r, g, b, a] = ToColourTypeLossy<SRGBA<float>>().Resolved();
    float v = std::max({r, g, b});

    if (v == 0.0f)
    {
      return lightenedBlack.ColourWithAlphaByte(AlphaByte());
    }

    float multiplier = std::min(1.0f, v + 0.33f) / v;

    return ConvertColour<SRGBA<uint8>>(SRGBA<float> {multiplier * r, multiplier * g, multiplier * b, a});
  }

  Colour Colour::Darkened() const noexcept
  {
    // Hardcode this common case for speed.
    if (IsInline() && AsInline() == white)
    {
      return darkenedWhite;
    }

    auto [r, g, b, a] = ToColourTypeLossy<SRGBA<float>>().Resolved();

    float v = std::max({r, g, b});
    float multiplier = std::max(0.0f, (v - 0.33f) / v);

    return ConvertColour<SRGBA<uint8>>(SRGBA<float> {multiplier * r, multiplier * g, multiplier * b, a});
  }

  double Colour::Lightness() const noexcept
  {
    // FIXME: Replace remaining uses with luminance.
    auto [r, g, b, a] = ToColourTypeLossy<SRGBA<float>>().Resolved();
    auto [min, max] = std::minmax({r, g, b});
    return 0.5 * (max + min);
  }

  bool Colour::AnyComponentIsNone() const noexcept
  {
    return CallOnUnderlyingType(
      [&]<typename ColorType>(const ColorType &underlyingColor)
      {
        if constexpr (SameType<ColorType, SRGBA<uint8>>)
        {
          return false;
        }
        else
        {
          return underlyingColor.Unresolved().AnyComponentIsNone();
        }
      });
  }

  Colour Colour::ColourWithAlpha(float alpha) const noexcept
  {
    return CallOnUnderlyingType(
      [&](const auto &underlyingColor) -> Colour
      {
        auto result = ColourWithOverriddenAlpha(underlyingColor, alpha);

        // FIXME: Why is preserving the semantic bit desired and/or correct here?
        if (IsSemantic())
        {
          return {result, ColourFlag::Semantic};
        }

        return {result};
      });
  }

  Colour Colour::InvertedColourWithAlpha(float alpha) const noexcept
  {
    return CallOnUnderlyingType(
      [&]<typename ColorType>(const ColorType &underlyingColor) -> Colour
      {
        // FIXME: Determine if there is a meaningful understanding of inversion that works
        // better for non-invertible color types like Lab or consider removing this in favor
        // of alternatives.
        if constexpr (ColorType::Model::IsInvertible)
        {
          return InvertedColourWithOverriddenAlpha(underlyingColor, alpha);
        }
        else
        {
          return InvertedColourWithOverriddenAlpha(ConvertColour<SRGBA<float>>(underlyingColor), alpha);
        }
      });
  }

  Colour Colour::SemanticColour() const noexcept
  {
    if (IsSemantic())
    {
      return *this;
    }

    if (IsOutOfLine())
    {
      return {ShareRef(AsOutOfLine()), Space(), ColourFlag::Semantic};
    }

    return {AsInline(), ColourFlag::Semantic};
  }

  ColourComponents<float, 4>
    Colour::ToResolvedColourComponentsInColourSpace(ColourSpace outputColorSpace) const noexcept
  {
    auto [inputColorSpace, components] = ColourSpaceAndResolvedColourComponents();
    return ConvertAndResolveColourComponents(inputColorSpace, components, outputColorSpace);
  }

  Pair<ColourSpace, ColourComponents<float, 4>>
    Colour::ColourSpaceAndResolvedColourComponents() const noexcept
  {
    if (IsOutOfLine())
    {
      return {Space(), ResolveColourComponents(AsOutOfLine().ResolvedComponents())};
    }

    return {ColourSpace::SRGB, AsColourComponents(ConvertColour<SRGBA<float>>(AsInline()).Resolved())};
  }

  bool IsBlack(const Colour &color) noexcept
  {
    return color.CallOnUnderlyingType([](const auto &underlyingColor)
                                      { return krys::IsBlack(underlyingColor); });
  }

  bool IsWhite(const Colour &color) noexcept
  {
    return color.CallOnUnderlyingType([](const auto &underlyingColor)
                                      { return krys::IsWhite(underlyingColor); });
  }

  Colour::DebugRGBAData Colour::DebugRGBA() const noexcept
  {
    auto [r, g, b, a] = ToColourTypeLossy<SRGBA<uint8>>().Resolved();
    return {r, g, b, a};
  }
}
