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
  // <'translate'> = none | <length-percentage> [ <length-percentage> <length>? ]?
  // https://drafts.csswg.org/css-transforms-2/#propdef-translate
  struct Translate
  {
    /// @brief The value as its function (a translate), for creating and serialising it.
    struct Function
    {
      TransformFunction Value;

      KRYS_NODISCARD bool operator==(const Function &) const noexcept = default;

      template <typename... F>
      decltype(auto) SwitchOn(F &&...) const;
    };

    Translate(css::keywords::None) noexcept : _value {null}
    {
    }

    Translate(Function &&value) noexcept : _value {krys::move(value.Value)}
    {
    }

    Translate(TransformFunction value) noexcept : _value {krys::move(value)}
    {
    }

    KRYS_NODISCARD bool IsRepresentableIn2D() const noexcept
    {
      return !_value || _value->IsRepresentableIn2D();
    }

    KRYS_NODISCARD bool Is3DOperation() const noexcept
    {
      return _value && _value->Is3DOperation();
    }

    KRYS_NODISCARD TransformFunctionSizeDependencies ComputeSizeDependencies() const noexcept;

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

    KRYS_NODISCARD bool operator==(const Translate &other) const noexcept
    {
      return _value == other._value;
    }

  private:
    friend struct style::Blending<Translate>;
    friend struct style::ToPlatform<Translate>;

    Maybe<TransformFunction> _value;
  };

  // MARK: Translate Operation

  template <typename... F>
  decltype(auto) Translate::Function::SwitchOn(F &&...f) const
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    const auto &protectedValue = Value.Get<TranslateFunction>();
    if (!protectedValue.Z.IsZero())
    {
      return visitor(css::SpaceSeparatedTuple {protectedValue.X, protectedValue.Y, protectedValue.Z});
    }
    if (!protectedValue.Y.IsKnownZero() || protectedValue.Y.IsPercent())
    {
      return visitor(css::SpaceSeparatedTuple {protectedValue.X, protectedValue.Y});
    }
    return visitor(css::SpaceSeparatedTuple {protectedValue.X});
  }

  // MARK: Translate

  template <typename T>
  bool Translate::HoldsAlternative() const noexcept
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
  decltype(auto) Translate::SwitchOn(F &&...f) const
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
  struct CSSValueConversion<css::computed::Translate>
  {
    KRYS_NODISCARD css::computed::Translate operator()(BuilderState &, const css::Value &) noexcept;
  };

  template <>
  struct CSSValueCreation<css::computed::Translate>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::Translate &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::Translate>
  {
    KRYS_NODISCARD css::computed::Translate Blend(const css::computed::Translate &,
                                                  const css::computed::Translate &,
                                                  const BlendingContext &) noexcept;
  };

  // MARK: - Platform

  template <>
  struct ToPlatform<css::computed::Translate>
  {
    KRYS_NODISCARD Maybe<TransformOperation> operator()(const css::computed::Translate &,
                                                        const SizeF &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::Translate::Function)
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::Translate)
