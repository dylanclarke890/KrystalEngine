/*
 * Copyright (C) 2012 Google Inc. All rights reserved.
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

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Grid/Computed/GridTrackBreadth.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::computed
{
  using namespace css::literals;

  struct GridTrackMinMaxParameters
  {
    GridTrackBreadth Min;
    GridTrackBreadth Max;

    KRYS_NODISCARD bool operator==(const GridTrackMinMaxParameters &) const noexcept = default;
  };

  using GridTrackMinMax = css::FunctionNotation<css::ValueId::Minmax, GridTrackMinMaxParameters>;

  template <size_t I>
  KRYS_NODISCARD const auto &get(const GridTrackMinMaxParameters &value) noexcept
  {
    if constexpr (!I)
    {
      return value.Min;
    }
    else if constexpr (I == 1)
    {
      return value.Max;
    }
  }

  using GridTrackFitContentLength = css::computed::LengthPercentage<css::NonNegative>;

  using GridTrackFitContent = css::FunctionNotation<css::ValueId::FitContent, GridTrackFitContentLength>;

  // This class represents a <track-size> from the spec. Although there are 3 different types of
  // <track-size> there is always an equivalent minmax() representation that could represent any of
  // them. The only special case is fit-content(argument) which is similar to minmax(auto,
  // max-content) except that the track size is clamped at argument if it is greater than the auto
  // minimum. At the GridTrackSize level we don't need to worry about clamping so we treat that case
  // exactly as auto.
  //
  // We're using a separate attribute to store fit-content argument even though we could directly use
  // _maxTrackBreadth. The reason why we don't do it is because the maxTrackBreadth() call is a hot
  // spot, so adding a conditional statement there (to distinguish between fit-content and any other
  // case) was causing a severe performance drop.

  // <track-size> = <track-breadth> | minmax( <inflexible-breadth> , <track-breadth> ) | fit-content(
  // <length-percentage [0,∞]> ) https://www.w3.org/TR/css-grid-2/#typedef-track-size
  struct GridTrackSize
  {
    using Breadth = GridTrackBreadth;
    using MinMax = GridTrackMinMax;
    using FitContent = GridTrackFitContent;

    GridTrackSize(css::keywords::Auto keyword) noexcept : _minTrackBreadth(keyword), _maxTrackBreadth(keyword)
    {
      CacheMinMaxTrackBreadthTypes();
    }

    GridTrackSize(css::UnitConstant<css::LengthUnit::Px> constant) noexcept
        : _minTrackBreadth(constant), _maxTrackBreadth(constant)
    {
      CacheMinMaxTrackBreadthTypes();
    }

    GridTrackSize(css::UnitConstant<css::PercentageUnit::Percentage> constant) noexcept
        : _minTrackBreadth(constant), _maxTrackBreadth(constant)
    {
      CacheMinMaxTrackBreadthTypes();
    }

    GridTrackSize(css::UnitConstant<css::FlexUnit::Fr> constant) noexcept
        : _minTrackBreadth(constant), _maxTrackBreadth(constant)
    {
      CacheMinMaxTrackBreadthTypes();
    }

    GridTrackSize(const Breadth &breadth) noexcept : _minTrackBreadth(breadth), _maxTrackBreadth(breadth)
    {
      CacheMinMaxTrackBreadthTypes();
    }

    GridTrackSize(Breadth &&breadth) noexcept
        : _minTrackBreadth(breadth), _maxTrackBreadth(krys::move(breadth))
    {
      CacheMinMaxTrackBreadthTypes();
    }

    GridTrackSize(const MinMax &minMax) noexcept
        : _type(Type::MinMax), _minTrackBreadth(minMax->Min), _maxTrackBreadth(minMax->Max)
    {
      CacheMinMaxTrackBreadthTypes();
    }

    GridTrackSize(MinMax &&minMax) noexcept
        : _type(Type::MinMax), _minTrackBreadth(krys::move(minMax->Min)),
          _maxTrackBreadth(krys::move(minMax->Max))
    {
      CacheMinMaxTrackBreadthTypes();
    }

    GridTrackSize(const FitContent &fitContent) noexcept
        : _type(Type::FitContent), _fitContentTrackLength(*fitContent)
    {
      CacheMinMaxTrackBreadthTypes();
    }

    GridTrackSize(FitContent &&fitContent) noexcept
        : _type(Type::FitContent), _fitContentTrackLength(krys::move(*fitContent))
    {
      CacheMinMaxTrackBreadthTypes();
    }

    KRYS_NODISCARD const GridTrackFitContentLength &FitContentTrackLength() const noexcept
    {
      krys_debug_assert(_type == Type::FitContent);
      return _fitContentTrackLength;
    }

    KRYS_NODISCARD const GridTrackBreadth &MinTrackBreadth() const noexcept
    {
      return _minTrackBreadth;
    }

    KRYS_NODISCARD const GridTrackBreadth &MaxTrackBreadth() const noexcept
    {
      return _maxTrackBreadth;
    }

    KRYS_NODISCARD bool IsBreadth() const noexcept
    {
      return _type == Type::Breadth;
    }

    KRYS_NODISCARD bool IsMinMax() const noexcept
    {
      return _type == Type::MinMax;
    }

    KRYS_NODISCARD bool IsFitContent() const noexcept
    {
      return _type == Type::FitContent;
    }

    KRYS_NODISCARD bool IsContentSized() const noexcept
    {
      return _minTrackBreadth.IsContentSized() || _maxTrackBreadth.IsContentSized();
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...) const;

    bool operator==(const GridTrackSize &other) const noexcept
    {
      return _type == other._type && _minTrackBreadth == other._minTrackBreadth
             && _maxTrackBreadth == other._maxTrackBreadth
             && _fitContentTrackLength == other._fitContentTrackLength;
    }

    void CacheMinMaxTrackBreadthTypes() noexcept
    {
      _minTrackBreadthIsAuto = MinTrackBreadth().IsLength() && MinTrackBreadth().Length().IsAuto();
      _minTrackBreadthIsMinContent =
        MinTrackBreadth().IsLength() && MinTrackBreadth().Length().IsMinContent();
      _minTrackBreadthIsMaxContent =
        MinTrackBreadth().IsLength() && MinTrackBreadth().Length().IsMaxContent();
      _maxTrackBreadthIsMaxContent =
        MaxTrackBreadth().IsLength() && MaxTrackBreadth().Length().IsMaxContent();
      _maxTrackBreadthIsMinContent =
        MaxTrackBreadth().IsLength() && MaxTrackBreadth().Length().IsMinContent();
      _maxTrackBreadthIsAuto = MaxTrackBreadth().IsLength() && MaxTrackBreadth().Length().IsAuto();
      _maxTrackBreadthIsFixed = MaxTrackBreadth().IsLength() && MaxTrackBreadth().Length().IsSpecified();

      // These values depend on the above ones so keep them here.
      _minTrackBreadthIsIntrinsic = _minTrackBreadthIsMaxContent || _minTrackBreadthIsMinContent
                                    || _minTrackBreadthIsAuto || IsFitContent();
      _maxTrackBreadthIsIntrinsic = _maxTrackBreadthIsMaxContent || _maxTrackBreadthIsMinContent
                                    || _maxTrackBreadthIsAuto || IsFitContent();
    }

    KRYS_NODISCARD bool HasIntrinsicMinTrackBreadth() const noexcept
    {
      return _minTrackBreadthIsIntrinsic;
    }

    KRYS_NODISCARD bool HasIntrinsicMaxTrackBreadth() const noexcept
    {
      return _maxTrackBreadthIsIntrinsic;
    }

    KRYS_NODISCARD bool HasMinOrMaxContentMinTrackBreadth() const noexcept
    {
      return _minTrackBreadthIsMaxContent || _minTrackBreadthIsMinContent;
    }

    KRYS_NODISCARD bool HasAutoMinTrackBreadth() const noexcept
    {
      return _minTrackBreadthIsAuto;
    }

    KRYS_NODISCARD bool HasAutoMaxTrackBreadth() const noexcept
    {
      return _maxTrackBreadthIsAuto;
    }

    KRYS_NODISCARD bool HasMaxContentMaxTrackBreadth() const noexcept
    {
      return _maxTrackBreadthIsMaxContent;
    }

    KRYS_NODISCARD bool HasMaxContentOrAutoMaxTrackBreadth() const noexcept
    {
      return _maxTrackBreadthIsMaxContent || _maxTrackBreadthIsAuto;
    }

    KRYS_NODISCARD bool HasMinContentMaxTrackBreadth() const noexcept
    {
      return _maxTrackBreadthIsMinContent;
    }

    KRYS_NODISCARD bool HasMinOrMaxContentMaxTrackBreadth() const noexcept
    {
      return _maxTrackBreadthIsMaxContent || _maxTrackBreadthIsMinContent;
    }

    KRYS_NODISCARD bool HasMaxContentMinTrackBreadth() const noexcept
    {
      return _minTrackBreadthIsMaxContent;
    }

    KRYS_NODISCARD bool HasMinContentMinTrackBreadth() const noexcept
    {
      return _minTrackBreadthIsMinContent;
    }

    KRYS_NODISCARD bool HasMaxContentMinTrackBreadthAndMaxContentMaxTrackBreadth() const noexcept
    {
      return _minTrackBreadthIsMaxContent && _maxTrackBreadthIsMaxContent;
    }

    KRYS_NODISCARD bool HasAutoOrMinContentMinTrackBreadthAndIntrinsicMaxTrackBreadth() const noexcept
    {
      return (_minTrackBreadthIsMinContent || _minTrackBreadthIsAuto) && _maxTrackBreadthIsIntrinsic;
    }

    KRYS_NODISCARD bool HasFixedMaxTrackBreadth() const noexcept
    {
      return _maxTrackBreadthIsFixed;
    }

  private:
    friend struct css::traits::Blend<GridTrackSize>;

    enum class Type : uint8
    {
      Breadth,
      MinMax,
      FitContent,
    };

    KRYS_NODISCARD Type GetType() const noexcept
    {
      return _type;
    }

    Type _type {Type::Breadth};
    GridTrackBreadth _minTrackBreadth {css::keywords::Auto {}};
    GridTrackBreadth _maxTrackBreadth {css::keywords::Auto {}};
    GridTrackFitContentLength _fitContentTrackLength {0_css_px};

    bool _minTrackBreadthIsAuto : 1;
    bool _maxTrackBreadthIsAuto : 1;
    bool _minTrackBreadthIsMaxContent : 1;
    bool _minTrackBreadthIsMinContent : 1;
    bool _maxTrackBreadthIsMaxContent : 1;
    bool _maxTrackBreadthIsMinContent : 1;
    bool _minTrackBreadthIsIntrinsic : 1;
    bool _maxTrackBreadthIsIntrinsic : 1;
    bool _maxTrackBreadthIsFixed : 1;
  };

  template <typename... F>
  decltype(auto) GridTrackSize::SwitchOn(F &&...f) const
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    switch (_type)
    {
      case Type::Breadth:    return visitor(_minTrackBreadth);

      case Type::FitContent: return visitor(GridTrackSize::FitContent {.Parameters = _fitContentTrackLength});

      case Type::MinMax:
        if (_minTrackBreadth.IsAuto() && _maxTrackBreadth.IsFlex())
        {
          return visitor(_maxTrackBreadth.GetFlex());
        }

        return visitor(GridTrackSize::MinMax {.Parameters = {
                                                .Min = _minTrackBreadth,
                                                .Max = _maxTrackBreadth,
                                              }});
    }

    krys_unreachable();
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::GridTrackMinMaxParameters> : SerialiseSeparated<ValueSeparator::Comma>
  {
  };

  template <>
  struct ToComputed<computed::GridTrackSize>
  {
    KRYS_NODISCARD computed::GridTrackSize operator()(const specified::GridTrackSize &,
                                                      const css::StyleBuilderState &) noexcept;
  };

  template <>
  struct Blend<computed::GridTrackSize>
  {
    KRYS_NODISCARD computed::GridTrackSize operator()(const computed::GridTrackSize &,
                                                      const computed::GridTrackSize &,
                                                      const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::GridTrackMinMaxParameters, 2)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::GridTrackSize)
