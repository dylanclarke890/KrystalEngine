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

#include "Krystal.Web/Css/Modules/Transforms/Computed/TransformFunctions.hpp"

namespace krys::web::css::computed
{
  // <'scale'> = none | [ <number> | <percentage> ]{1,3}
  // https://drafts.csswg.org/css-transforms-2/#propdef-scale
  struct Scale
  {
    /// @brief The value as its function (a scale), for creating and serialising it.
    struct Function
    {
      TransformFunction Value;

      KRYS_NODISCARD bool operator==(const Function &) const noexcept = default;

      template <typename... F>
      decltype(auto) SwitchOn(F &&...) const;
    };

    Scale(css::keywords::None) noexcept : _value {null}
    {
    }

    Scale(Function &&value) noexcept : _value {krys::move(value.Value)}
    {
    }

    Scale(TransformFunction value) noexcept : _value {krys::move(value)}
    {
    }

    KRYS_NODISCARD bool AffectedByTransformOrigin() const noexcept
    {
      return _value && !_value->IsIdentity();
    }

    KRYS_NODISCARD bool IsRepresentableIn2D() const noexcept
    {
      return !_value || _value->IsRepresentableIn2D();
    }

    KRYS_NODISCARD bool Is3DOperation() const noexcept
    {
      return _value && _value->Is3DOperation();
    }

    void Apply(TransformationMatrix &, const SizeF &) const noexcept;

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return !_value;
    }

    KRYS_NODISCARD bool IsFunction() const noexcept
    {
      return !!_value;
    }

    template <typename>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept;

    template <typename... F>
    decltype(auto) SwitchOn(F &&...) const;

    KRYS_NODISCARD bool operator==(const Scale &other) const noexcept
    {
      return _value == other._value;
    }

  private:
    friend struct style::Blending<Scale>;
    friend struct style::ToPlatform<Scale>;

    Maybe<TransformFunction> _value;
  };

  // MARK: Scale Function

  template <typename... F>
  decltype(auto) Scale::Function::SwitchOn(F &&...f) const
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    const auto &protectedValue = Value.Get<ScaleFunction>();
    if (protectedValue.Z != 1)
    {
      return visitor(css::SpaceSeparatedTuple {protectedValue.X, protectedValue.Y, protectedValue.Z});
    }
    if (protectedValue.X != protectedValue.Y)
    {
      return visitor(css::SpaceSeparatedTuple {protectedValue.X, protectedValue.Y});
    }
    return visitor(protectedValue.X);
  }

  // MARK: Scale

  template <typename T>
  bool Scale::HoldsAlternative() const noexcept
  {
    if constexpr (std::same_as<T, css::keywords::None>)
    {
      return IsNone();
    }
    else if constexpr (std::same_as<T, Function>)
    {
      return IsFunction();
    }
  }

  template <typename... F>
  decltype(auto) Scale::SwitchOn(F &&...f) const
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    if (!_value)
    {
      return visitor(css::keywords::None {});
    }
    return visitor(Function {*_value});
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::Scale>
  {
    KRYS_NODISCARD css::computed::Scale operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::Scale>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::Scale &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::Scale>
  {
    KRYS_NODISCARD css::computed::Scale Blend(const css::computed::Scale &, const css::computed::Scale &,
                                              const BlendingContext &) noexcept;
  };

  // MARK: - Platform

  template <>
  struct ToPlatform<css::computed::Scale>
  {
    KRYS_NODISCARD Maybe<TransformOperation> operator()(const css::computed::Scale &, const SizeF &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::Scale::Function)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::Scale)
