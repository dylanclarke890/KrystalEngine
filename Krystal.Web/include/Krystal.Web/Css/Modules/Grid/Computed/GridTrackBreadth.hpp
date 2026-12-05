/*
 * Copyright (C) 2013 Google Inc. All rights reserved.
 * Copyright (C) 2013, 2014 Igalia S.L.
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

#include "Krystal.Web/Css/Modules/Values/Computed/LengthWrapper.hpp"

namespace krys::web::css::computed
{
  using namespace css::literals;

  // FIXME: Make LengthWrapperBase support additional numeric types in addition to the <length-percentage> one
  // and then replace GridTrackBreadth with that.

  struct GridTrackBreadthLength
      : css::computed::LengthWrapperBase<css::computed::LengthPercentage<css::NonNegative>,
                                         css::keywords::MinContent, css::keywords::MaxContent,
                                         css::keywords::Auto>
  {
    using Base::Base;

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsMinContent() const noexcept
    {
      return HoldsAlternative<css::keywords::MinContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsMaxContent() const noexcept
    {
      return HoldsAlternative<css::keywords::MaxContent>();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE bool IsAuto() const noexcept
    {
      return HoldsAlternative<css::keywords::Auto>();
    }
  };

  // <track-breadth> = <length-percentage [0,inf]> | <flex [0,inf]> | min-content | max-content | auto
  // https://www.w3.org/TR/css-grid-1/#typedef-track-breadth
  class GridTrackBreadth
  {
  public:
    using Fixed = GridTrackBreadthLength::Fixed;
    using Percentage = GridTrackBreadthLength::Percentage;
    using Calc = GridTrackBreadthLength::Calc;
    using Flex = css::computed::Flex<css::NonNegative>;

    GridTrackBreadth(Fixed fixed) noexcept
        : _length(fixed), _flex(0_css_fr), _type(GridTrackBreadthType::Length)
    {
    }

    GridTrackBreadth(Percentage percent) noexcept
        : _length(percent), _flex(0_css_fr), _type(GridTrackBreadthType::Length)
    {
    }

    GridTrackBreadth(GridTrackBreadthLength &&length) noexcept
        : _length(krys::move(length)), _flex(0_css_fr), _type(GridTrackBreadthType::Length)
    {
    }

    GridTrackBreadth(Flex flex) noexcept : _length(0_css_px), _flex(flex), _type(GridTrackBreadthType::Flex)
    {
    }

    GridTrackBreadth(css::keywords::MinContent keyword) noexcept
        : _length(keyword), _flex(0_css_fr), _type(GridTrackBreadthType::Length)
    {
    }

    GridTrackBreadth(css::keywords::MaxContent keyword) noexcept
        : _length(keyword), _flex(0_css_fr), _type(GridTrackBreadthType::Length)
    {
    }

    GridTrackBreadth(css::keywords::Auto keyword) noexcept
        : _length(keyword), _flex(0_css_fr), _type(GridTrackBreadthType::Length)
    {
    }

    GridTrackBreadth(css::ValueLiteral<css::LengthUnit::Px> literal) noexcept
        : _length(literal), _flex(0_css_fr), _type(GridTrackBreadthType::Length)
    {
    }

    GridTrackBreadth(css::ValueLiteral<css::PercentageUnit::Percentage> literal) noexcept
        : _length(literal), _flex(0_css_fr), _type(GridTrackBreadthType::Length)
    {
    }

    GridTrackBreadth(css::ValueLiteral<css::FlexUnit::Fr> literal) noexcept
        : _length(0_css_px), _flex(literal), _type(GridTrackBreadthType::Flex)
    {
    }

    KRYS_NODISCARD bool IsLength() const noexcept
    {
      return _type == GridTrackBreadthType::Length;
    }

    KRYS_NODISCARD bool IsFlex() const noexcept
    {
      return _type == GridTrackBreadthType::Flex;
    }

    KRYS_NODISCARD const GridTrackBreadthLength &Length() const noexcept
    {
      krys_debug_assert(IsLength());
      return _length;
    }

    KRYS_NODISCARD Flex GetFlex() const noexcept
    {
      krys_debug_assert(IsFlex());
      return _flex;
    }

    KRYS_NODISCARD bool IsPercentOrCalculated() const noexcept
    {
      return _type == GridTrackBreadthType::Length && _length.IsPercentOrCalculated();
    }

    KRYS_NODISCARD bool IsContentSized() const noexcept
    {
      return _type == GridTrackBreadthType::Length
             && (_length.IsAuto() || _length.IsMinContent() || _length.IsMaxContent());
    }

    KRYS_NODISCARD bool IsAuto() const noexcept
    {
      return _type == GridTrackBreadthType::Length && _length.IsAuto();
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsFlex())
      {
        return visitor(_flex);
      }
      return krys::SwitchOn(_length, [&](const auto &value) { return visitor(value); });
    }

    KRYS_NODISCARD bool operator==(const GridTrackBreadth &) const noexcept = default;

  private:
    GridTrackBreadthLength _length;
    Flex _flex;

    enum class GridTrackBreadthType : bool
    {
      Length,
      Flex,
    };

    GridTrackBreadthType _type;
  };
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::GridTrackBreadth>
  {
    KRYS_NODISCARD css::computed::GridTrackBreadth operator()(BuilderState &,
                                                              const css::PrimitiveValue &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::GridTrackBreadth>
  {
    KRYS_NODISCARD static css::computed::GridTrackBreadth Blend(const css::computed::GridTrackBreadth &,
                                                                const css::computed::GridTrackBreadth &,
                                                                const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::GridTrackBreadthLength)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::GridTrackBreadth)
