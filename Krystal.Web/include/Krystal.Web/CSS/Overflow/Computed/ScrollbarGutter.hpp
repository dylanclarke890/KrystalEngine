/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct ScrollbarGutter;
}

namespace krys::web::css::computed
{
  /// @see https://www.w3.org/TR/css-overflow-3/#propdef-scrollbar-gutter
  struct ScrollbarGutter
  {
    constexpr ScrollbarGutter(keywords::Auto) noexcept : _type {Type::Auto}
    {
    }

    constexpr ScrollbarGutter(keywords::Stable) noexcept : _type {Type::Stable}
    {
    }

    constexpr ScrollbarGutter(keywords::Stable, keywords::BothEdges) noexcept : _type {Type::StableBothEdges}
    {
    }

    KRYS_NODISCARD constexpr bool IsAuto() const noexcept
    {
      return _type == Type::Auto;
    }

    KRYS_NODISCARD constexpr bool IsStable() const noexcept
    {
      return _type == Type::Stable;
    }

    KRYS_NODISCARD constexpr bool IsStableBothEdges() const noexcept
    {
      return _type == Type::StableBothEdges;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      switch (_type)
      {
        case Type::Auto:   return visitor(keywords::Auto {});
        case Type::Stable: return visitor(keywords::Stable {});
        case Type::StableBothEdges:
          return visitor(css::CreateSpaceSeparated(keywords::Stable {}, keywords::BothEdges {}));
      }
      krys_unreachable();
    }

    KRYS_NODISCARD constexpr bool operator==(const ScrollbarGutter &) const noexcept = default;

  private:
    enum Type : uint8
    {
      Auto,
      Stable,
      StableBothEdges,
    };

    Type _type;
  };

  KRYS_NODISCARD constexpr ScrollbarGutter InitialScrollbarGutter() noexcept
  {
    return keywords::Auto {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ScrollbarGutter>
  {
    KRYS_NODISCARD computed::ScrollbarGutter operator()(const specified::ScrollbarGutter &) noexcept;
  };

  template <>
  struct Shape<computed::ScrollbarGutter> : VariantShape
  {
  };
}
