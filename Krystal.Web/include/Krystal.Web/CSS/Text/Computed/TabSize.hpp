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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Text/Specified/TabSize.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/TupleLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/CSS/Values/Units/UnitConstant.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web
{
  class TabSize;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-text-3/#propdef-tab-size
  struct TabSize
  {
    using Spaces = computed::Number<NonNegative, float>;
    using Length = computed::Length<NonNegative, float>;

    constexpr TabSize(UnitConstant<NumberUnit::Number> constant) noexcept : _value {Spaces {constant}}
    {
    }

    constexpr TabSize(UnitConstant<LengthUnit::Px> constant) noexcept : _value {Length {constant}}
    {
    }

    constexpr TabSize(Spaces spaces) noexcept : _value {spaces}
    {
    }

    constexpr TabSize(Length length) noexcept : _value {length}
    {
    }

    KRYS_NODISCARD constexpr bool IsSpaces() const noexcept
    {
      return HoldsAlternative<Spaces>();
    }

    KRYS_NODISCARD constexpr bool IsLength() const noexcept
    {
      return HoldsAlternative<Length>();
    }

    KRYS_NODISCARD constexpr Maybe<Spaces> TrySpaces() const noexcept
    {
      return IsSpaces() ? Maybe(std::get<Spaces>(_value)) : null;
    }

    KRYS_NODISCARD constexpr Maybe<Length> TryLength() const noexcept
    {
      return IsLength() ? Maybe(std::get<Length>(_value)) : null;
    }

    template <typename U>
    KRYS_NODISCARD constexpr bool HoldsAlternative() const noexcept
    {
      return krys::HoldsAlternative<U>(_value);
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      return krys::SwitchOn(_value, std::forward<F>(f)...);
    }

    KRYS_NODISCARD constexpr bool operator==(const TabSize &) const noexcept = default;

    KRYS_NODISCARD constexpr bool HasSameType(const TabSize &other) const noexcept
    {
      return _value.index() == other._value.index();
    }

  private:
    friend struct traits::Blend<TabSize>;

    Variant<Spaces, Length> _value;
  };

  KRYS_NODISCARD constexpr TabSize InitialTabSize() noexcept
  {
    using namespace css::literals;
    return 8_css_number;
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::TabSize>
  {
    KRYS_NODISCARD computed::TabSize operator()(const specified::TabSize &,
                                                const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::TabSize>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::TabSize &, const computed::TabSize &) noexcept;

    KRYS_NODISCARD computed::TabSize operator()(const computed::TabSize &, const computed::TabSize &,
                                                const BlendingContext &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::TabSize>
  {
    KRYS_NODISCARD web::TabSize operator()(const computed::TabSize &, ZoomFactor) noexcept;
  };

  /// @brief The tab size text is measured with at @p zoom: null where white space collapses, as tabs do
  /// with it.
  KRYS_NODISCARD Maybe<web::TabSize> UsedTabSize(const computed::TabSize &tabSize, bool collapseWhiteSpace,
                                                 ZoomFactor zoom) noexcept;
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::TabSize> : VariantShape
  {
  };
}
