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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"

namespace krys::web::css::computed
{
  struct BackgroundSizeLength
      : css::computed::LengthWrapperBase<css::computed::LengthPercentage<css::NonNegative>,
                                         css::keywords::Auto>
  {
    using Base::Base;

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsAuto() const noexcept
    {
      return HoldsAlternative<css::keywords::Auto>();
    }

    KRYS_NODISCARD bool IsKnownZeroOrAuto() const noexcept
    {
      return SwitchOn([](const Base::Fixed &fixed) { return fixed.IsZero(); },
                      [](const Base::Percentage &percentage) { return percentage.IsZero(); },
                      [](const Base::Calc &) { return false; },
                      [](const css::keywords::Auto &) { return true; });
    }
  };

  // <bg-size> = [ <length-percentage [0,∞]> | auto ]{1,2}@(default=auto) | cover | contain
  // https://www.w3.org/TR/css-backgrounds-3/#typedef-bg-size
  struct BackgroundSize
  {
    using LengthSize = css::SpaceSeparatedSize<BackgroundSizeLength>;

    BackgroundSize(css::keywords::Auto keyword) noexcept : _value {LengthSize {keyword, keyword}}
    {
    }

    BackgroundSize(BackgroundSizeLength value) noexcept
        : _value {LengthSize {krys::move(value), css::keywords::Auto {}}}
    {
    }

    BackgroundSize(LengthSize &&value) noexcept : _value {krys::move(value)}
    {
    }

    BackgroundSize(css::keywords::Cover keyword) noexcept : _value {keyword}
    {
    }

    BackgroundSize(css::keywords::Contain contain) noexcept : _value {contain}
    {
    }

    KRYS_NODISCARD bool IsCover() const noexcept
    {
      return krys::HoldsAlternative<css::keywords::Cover>(_value);
    }

    KRYS_NODISCARD bool IsContain() const noexcept
    {
      return krys::HoldsAlternative<css::keywords::Contain>(_value);
    }

    KRYS_NODISCARD bool IsLengthSize() const noexcept
    {
      return krys::HoldsAlternative<LengthSize>(_value);
    }

    KRYS_NODISCARD Maybe<LengthSize> TryLengthSize() const noexcept
    {
      if (auto *lengthSize = std::get_if<LengthSize>(&_value))
      {
        return Maybe(*lengthSize);
      }
      return {};
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    // FIXME: This name is confusing, given it can't really guarantee empty.
    KRYS_NODISCARD bool IsEmpty() const noexcept
    {
      if (auto *lengthSize = std::get_if<LengthSize>(&_value))
      {
        return lengthSize->Width().IsKnownZeroOrAuto() || lengthSize->Height().IsKnownZeroOrAuto();
      }
      return false;
    }

    KRYS_NODISCARD bool SpecifiedHeight() const noexcept
    {
      if (auto *lengthSize = std::get_if<LengthSize>(&_value))
      {
        return !lengthSize->Height().IsAuto();
      }
      return false;
    }

    KRYS_NODISCARD bool SpecifiedWidth() const noexcept
    {
      if (auto *lengthSize = std::get_if<LengthSize>(&_value))
      {
        return !lengthSize->Width().IsAuto();
      }
      return false;
    }

    KRYS_NODISCARD bool operator==(const BackgroundSize &) const noexcept = default;

    KRYS_NODISCARD bool HasSameType(const BackgroundSize &other) const noexcept
    {
      return _value.index() == other._value.index();
    }

  private:
    Variant<LengthSize, css::keywords::Cover, css::keywords::Contain> _value;
  };
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::BackgroundSize>
  {
    KRYS_NODISCARD css::computed::BackgroundSize operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::BackgroundSize>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::BackgroundSize &) noexcept;
  };

  // MARK: - Serialization

  template <>
  struct Serialiser<css::computed::BackgroundSize>
  {
    void operator()(StringBuilder &, const css::SerialisationContext &, const RenderStyle &,
                    const css::computed::BackgroundSize &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::BackgroundSize>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::BackgroundSize &,
                                        const css::computed::BackgroundSize &) noexcept;

    KRYS_NODISCARD static css::computed::BackgroundSize Blend(const css::computed::BackgroundSize &,
                                                              const css::computed::BackgroundSize &,
                                                              const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::BackgroundSizeLength)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::BackgroundSize)
