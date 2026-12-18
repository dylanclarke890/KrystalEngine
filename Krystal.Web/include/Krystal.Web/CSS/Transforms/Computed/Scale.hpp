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
#include "Krystal.Web/CSS/Transforms/Computed/TransformFunctions.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Scale.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-transforms-2/#propdef-scale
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

    Scale(keywords::None) noexcept : _value {null}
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
    friend struct traits::Blend<Scale>;
    friend struct css::ToPlatform<Scale>;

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
      return visitor(css::CreateSpaceSeparated(protectedValue.X, protectedValue.Y, protectedValue.Z));
    }
    if (protectedValue.X != protectedValue.Y)
    {
      return visitor(css::CreateSpaceSeparated(protectedValue.X, protectedValue.Y));
    }
    return visitor(protectedValue.X);
  }

  // MARK: Scale

  template <typename T>
  bool Scale::HoldsAlternative() const noexcept
  {
    if constexpr (std::same_as<T, keywords::None>)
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
      return visitor(keywords::None {});
    }
    return visitor(Function {*_value});
  }

  KRYS_NODISCARD inline Scale InitialScale() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::Scale>
  {
    KRYS_NODISCARD computed::Scale operator()(const specified::Scale &, const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::Scale>
  {
    KRYS_NODISCARD computed::Scale operator()(const computed::Scale &, const computed::Scale &,
                                              const BlendingContext &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::Scale>
  {
    KRYS_NODISCARD Maybe<TransformOperation> operator()(const computed::Scale &, const SizeF &) noexcept;
  };
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::Scale::Function> : VariantShape
  {
  };

  template <>
  struct Shape<computed::Scale> : VariantShape
  {
  };
}
