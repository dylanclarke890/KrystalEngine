/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Color/Specified/Types/KeywordColor.hpp"
#include "Krystal.Colour/NamedColours.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/Color/PlatformColorResolutionState.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD constexpr bool IsVGAPaletteColor(KeywordId id) noexcept
    {
      // @see https://drafts.csswg.org/css-color-4/#named-colors
      // "16 of CSS's named colors come from the VGA palette originally, and were then adopted into HTML"
      return id >= KeywordId::Aqua && id <= KeywordId::Grey;
    }

    KRYS_NODISCARD constexpr bool IsNonVGANamedColor(KeywordId id) noexcept
    {
      // @see https://drafts.csswg.org/css-color-4/#named-colors
      return id >= KeywordId::Aliceblue && id <= KeywordId::Yellowgreen;
    }
  }
}

namespace krys::web::css::specified
{
  bool IsAbsoluteColorKeyword(KeywordId id) noexcept
  {
    // @see https://drafts.csswg.org/css-color-4/#typedef-absolute-color
    return IsVGAPaletteColor(id) || IsNonVGANamedColor(id) || id == KeywordId::Alpha
           || id == KeywordId::Transparent;
  }

  bool IsCurrentColorKeyword(KeywordId id) noexcept
  {
    return id == KeywordId::Currentcolor;
  }

  bool IsSystemColorKeyword(KeywordId id) noexcept
  {
    // @see https://drafts.csswg.org/css-color-4/#css-system-colors
    return (id >= KeywordId::Canvas && id <= KeywordId::InternalDocumentTextColor) || id == KeywordId::Text
           || IsDeprecatedSystemColorKeyword(id);
  }

  bool IsDeprecatedSystemColorKeyword(KeywordId id) noexcept
  {
    // @see https://drafts.csswg.org/css-color-4/#deprecated-system-colors
    return (id >= KeywordId::Activeborder && id <= KeywordId::Windowtext) || id == KeywordId::Menu;
  }

  bool IsColorKeyword(KeywordId id, EnumSet<ColorType> allowedColorTypes) noexcept
  {
    return (allowedColorTypes.contains(ColorType::Absolute) && IsAbsoluteColorKeyword(id))
           || (allowedColorTypes.contains(ColorType::Current) && IsCurrentColorKeyword(id))
           || (allowedColorTypes.contains(ColorType::System) && IsSystemColorKeyword(id));
  }

  bool IsColorKeyword(KeywordId id) noexcept
  {
    return IsAbsoluteColorKeyword(id) || IsCurrentColorKeyword(id) || IsSystemColorKeyword(id);
  }

  Colour ColorFromAbsoluteKeyword(KeywordId keyword) noexcept
  {
    krys_debug_assert(IsAbsoluteColorKeyword(keyword));

    // FIXME: Investigate if this should be a constexpr map for performance.

    if (auto namedColor = FindNamedColour(ToString(keyword)))
    {
      return *namedColor;
    }
    krys_debug_assert_msg(false, "Every absolute colour keyword is a named colour.");
    return {};
  }

  Colour ColorFromKeyword(KeywordId keyword, ColorOptions options) noexcept
  {
    if (IsAbsoluteColorKeyword(keyword))
    {
      return ColorFromAbsoluteKeyword(keyword);
    }

    return RenderTheme::Singleton().SystemColor(keyword, options);
  }

  Colour CreateColor(const KeywordColor &unresolved, PlatformColorResolutionState &state) noexcept
  {
    switch (unresolved.Value)
    {
      case KeywordId::InternalDocumentTextColor: return state.InternalDocumentTextColor();
      case KeywordId::WebkitLink:                return state.WebkitLink();
      case KeywordId::WebkitActivelink:          return state.WebkitActiveLink();
      case KeywordId::WebkitFocusRingColor:      return state.WebkitFocusRingColor();
      case KeywordId::Currentcolor:              return state.CurrentColor();
      default:                                   return ColorFromKeyword(unresolved.Value, state.KeywordOptions);
    }
  }

  bool ContainsCurrentColor(const KeywordColor &unresolved) noexcept
  {
    return IsCurrentColorKeyword(unresolved.Value);
  }

  bool ContainsColorSchemeDependentColor(const KeywordColor &unresolved) noexcept
  {
    return IsSystemColorKeyword(unresolved.Value);
  }
}

namespace krys::web::css::traits
{
  void Serialise<specified::KeywordColor>::operator()(StringBuilder &builder,
                                                      const specified::KeywordColor &value) noexcept
  {
    builder.Append(ToLower(value.Value));
  }
}
