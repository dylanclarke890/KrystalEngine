/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/CSS/Motion/Specified/OffsetRotate.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  class ComputationContext;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/motion-1/#propdef-offset-rotate
  struct OffsetRotate
  {
    using Angle = computed::Angle<All, float>;

    constexpr OffsetRotate(keywords::Auto keyword) noexcept : _angle {0}, _autoKeyword {keyword}
    {
    }

    constexpr OffsetRotate(Maybe<keywords::Auto> autoKeyword, Angle angle) noexcept
        : _angle(angle), _autoKeyword(autoKeyword)
    {
    }

    KRYS_NODISCARD bool HasAuto() const noexcept
    {
      return _autoKeyword.has_value();
    }

    KRYS_NODISCARD Maybe<keywords::Auto> AutoKeyword() const noexcept
    {
      return _autoKeyword;
    }

    KRYS_NODISCARD Angle GetAngle() const noexcept
    {
      return _angle;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (_autoKeyword)
      {
        return visitor(css::CreateSpaceSeparated(*_autoKeyword, _angle));
      }
      return visitor(_angle);
    }

    KRYS_NODISCARD constexpr bool operator==(const OffsetRotate &) const noexcept = default;

  private:
    Angle _angle;
    Maybe<keywords::Auto> _autoKeyword;
  };

  KRYS_NODISCARD constexpr OffsetRotate InitialOffsetRotate() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::OffsetRotate>
  {
    KRYS_NODISCARD computed::OffsetRotate operator()(const specified::OffsetRotate &,
                                                     const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::OffsetRotate>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::OffsetRotate &,
                                        const computed::OffsetRotate &) noexcept;

    KRYS_NODISCARD computed::OffsetRotate operator()(const computed::OffsetRotate &,
                                                     const computed::OffsetRotate &,
                                                     const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::OffsetRotate> : VariantShape
  {
  };
}
