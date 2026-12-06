/*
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

#pragma once

#include "Krystal.Web/Css/Modules/Values/Computed/Ratio.hpp"

namespace krys::web::css::computed
{
  using namespace literals;

  enum class AspectRatioType : uint8
  {
    Auto,
    Ratio,
    AutoAndRatio,
    AutoZero,
  };

  consteval AspectRatioType MaxEnumValue(AspectRatioType) noexcept
  {
    return AspectRatioType::AutoZero;
  }

  // <'aspect-ratio'> = auto || <ratio>
  // https://drafts.csswg.org/css-sizing-4/#propdef-aspect-ratio
  struct AspectRatio
  {
    AspectRatio(keywords::Auto) noexcept : _type {AspectRatioType::Auto}, _ratio {0_css_number, 0_css_number}
    {
    }

    AspectRatio(keywords::Auto, css::computed::Ratio ratio) noexcept
        : _type {AspectRatioType::AutoAndRatio}, _ratio {ratio}
    {
    }

    AspectRatio(css::computed::Ratio ratio) noexcept
        : _type {(!ratio.Numerator.Value || !ratio.Denominator.Value) ? AspectRatioType::AutoZero
                                                                      : AspectRatioType::Ratio},
          _ratio {ratio}
    {
    }

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return _type == AspectRatioType::Auto;
    }

    KRYS_NODISCARD bool IsAutoAndRatio() const noexcept
    {
      return _type == AspectRatioType::AutoAndRatio;
    }

    KRYS_NODISCARD bool IsAutoZero() const noexcept
    {
      return _type == AspectRatioType::AutoZero;
    }

    KRYS_NODISCARD bool IsRatio() const noexcept
    {
      return _type == AspectRatioType::Ratio;
    }

    KRYS_NODISCARD bool HasRatio() const noexcept
    {
      return IsRatio() || IsAutoAndRatio();
    }

    KRYS_NODISCARD Maybe<css::computed::Ratio> TryRatio() const noexcept
    {
      if (IsAuto())
      {
        return {};
      }
      return _ratio;
    }

    KRYS_NODISCARD css::computed::Number<NonNegative> Width() const noexcept
    {
      return _ratio.Numerator;
    }

    KRYS_NODISCARD css::computed::Number<NonNegative> Height() const noexcept
    {
      return _ratio.Denominator;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      switch (_type)
      {
        case AspectRatioType::Auto:         return visitor(keywords::Auto {});
        case AspectRatioType::AutoZero:
        case AspectRatioType::Ratio:        return visitor(_ratio);
        case AspectRatioType::AutoAndRatio: return visitor(SpaceSeparatedTuple {keywords::Auto {}, _ratio});
      }
      krys_unreachable();
    }

    KRYS_NODISCARD bool operator==(const AspectRatio &) const noexcept = default;

  private:
    friend struct style::Blending<AspectRatio>;

    AspectRatio(AspectRatioType type, css::computed::Ratio ratio) noexcept : _type {type}, _ratio {ratio}
    {
    }

    AspectRatioType _type;
    css::computed::Ratio _ratio;
  };
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::AspectRatio>
  {
    KRYS_NODISCARD css::computed::AspectRatio operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::AspectRatio>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::AspectRatio &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::AspectRatio>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::AspectRatio &,
                                        const css::computed::AspectRatio &) noexcept;

    static css::computed::AspectRatio Blend(const css::computed::AspectRatio &,
                                            const css::computed::AspectRatio &, const RenderStyle &,
                                            const RenderStyle &, const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::AspectRatio);
