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

#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <'scrollbar-gutter'> = auto | stable && both-edges?
  // https://www.w3.org/TR/css-overflow-3/#propdef-scrollbar-gutter
  struct ScrollbarGutter
  {
    constexpr ScrollbarGutter(css::keywords::Auto) noexcept : _type {Type::Auto}
    {
    }

    constexpr ScrollbarGutter(css::keywords::Stable) noexcept : _type {Type::Stable}
    {
    }

    constexpr ScrollbarGutter(css::keywords::Stable, css::keywords::BothEdges) noexcept
        : _type {Type::StableBothEdges}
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
        case Type::Auto:   return visitor(css::keywords::Auto {});
        case Type::Stable: return visitor(css::keywords::Stable {});
        case Type::StableBothEdges:
          return visitor(css::SpaceSeparatedTuple {css::keywords::Stable {}, css::keywords::BothEdges {}});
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
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::ScrollbarGutter>
  {
    KRYS_NODISCARD css::computed::ScrollbarGutter operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::ScrollbarGutter>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::ScrollbarGutter &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ScrollbarGutter)
