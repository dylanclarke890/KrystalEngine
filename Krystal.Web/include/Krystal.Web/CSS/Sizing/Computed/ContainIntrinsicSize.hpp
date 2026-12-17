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
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  struct ContainIntrinsicSize;
}

namespace krys::web::css::computed
{
  using namespace literals;

  enum class ContainIntrinsicSizeType : uint8
  {
    None,
    Length,
    AutoAndLength,
    AutoAndNone,
  };

  consteval ContainIntrinsicSizeType MaxEnumValue(ContainIntrinsicSizeType) noexcept
  {
    return ContainIntrinsicSizeType::AutoAndNone;
  }

  /// @see https://drafts.csswg.org/css-sizing-4/#intrinsic-size-override
  struct ContainIntrinsicSize
  {
    using Length = computed::Length<NonNegative, float>;

    ContainIntrinsicSize(keywords::None) noexcept : _type {ContainIntrinsicSizeType::None}, _length {0_css_px}
    {
    }

    ContainIntrinsicSize(Length length) noexcept : _type {ContainIntrinsicSizeType::Length}, _length {length}
    {
    }

    ContainIntrinsicSize(UnitConstant<LengthUnit::Px> constant) noexcept
        : _type {ContainIntrinsicSizeType::Length}, _length {constant}
    {
    }

    ContainIntrinsicSize(keywords::Auto, Length length) noexcept
        : _type {ContainIntrinsicSizeType::AutoAndLength}, _length {length}
    {
    }

    ContainIntrinsicSize(keywords::Auto, keywords::None) noexcept
        : _type {ContainIntrinsicSizeType::AutoAndNone}, _length {0_css_px}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return _type == ContainIntrinsicSizeType::None;
    }

    KRYS_NODISCARD bool IsAutoAndNone() const noexcept
    {
      return _type == ContainIntrinsicSizeType::AutoAndNone;
    }

    KRYS_NODISCARD bool HasAuto() const noexcept
    {
      return _type == ContainIntrinsicSizeType::AutoAndLength
             || _type == ContainIntrinsicSizeType::AutoAndNone;
    }

    KRYS_NODISCARD bool HasLength() const noexcept
    {
      return _type == ContainIntrinsicSizeType::Length || _type == ContainIntrinsicSizeType::AutoAndLength;
    }

    KRYS_NODISCARD Maybe<Length> TryLength() const noexcept
    {
      switch (_type)
      {
        case ContainIntrinsicSizeType::None:
        case ContainIntrinsicSizeType::AutoAndNone:   return {};
        case ContainIntrinsicSizeType::Length:
        case ContainIntrinsicSizeType::AutoAndLength: return _length;
      }
      krys_unreachable();
    }

    KRYS_NODISCARD ContainIntrinsicSize AddingAuto() const noexcept
    {
      switch (_type)
      {
        case ContainIntrinsicSizeType::None:
          return ContainIntrinsicSize {keywords::Auto {}, keywords::None {}};
        case ContainIntrinsicSizeType::Length:        return ContainIntrinsicSize {keywords::Auto {}, _length};
        case ContainIntrinsicSizeType::AutoAndNone:
        case ContainIntrinsicSizeType::AutoAndLength: return *this;
      }
      krys_unreachable();
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      switch (_type)
      {
        case ContainIntrinsicSizeType::None:   return visitor(keywords::None {});
        case ContainIntrinsicSizeType::Length: return visitor(_length);
        case ContainIntrinsicSizeType::AutoAndLength:
          return visitor(CreateSpaceSeparated(keywords::Auto {}, _length));
        case ContainIntrinsicSizeType::AutoAndNone:
          return visitor(CreateSpaceSeparated(keywords::Auto {}, keywords::None {}));
      }
      krys_unreachable();
    }

    KRYS_NODISCARD bool operator==(const ContainIntrinsicSize &) const noexcept = default;

  private:
    friend struct traits::Blend<ContainIntrinsicSize>;

    ContainIntrinsicSize(ContainIntrinsicSizeType type, Length length) noexcept
        : _type {type}, _length {length}
    {
    }

    ContainIntrinsicSizeType _type;
    Length _length;
  };

  KRYS_NODISCARD inline ContainIntrinsicSize InitialContainIntrinsicWidth() noexcept
  {
    return keywords::None {};
  }

  KRYS_NODISCARD inline ContainIntrinsicSize InitialContainIntrinsicHeight() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::ContainIntrinsicSize>
  {
    KRYS_NODISCARD computed::ContainIntrinsicSize operator()(const specified::ContainIntrinsicSize &,
                                                             const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::ContainIntrinsicSize>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::ContainIntrinsicSize &,
                                        const computed::ContainIntrinsicSize &) noexcept;

    KRYS_NODISCARD computed::ContainIntrinsicSize operator()(const computed::ContainIntrinsicSize &,
                                                             const computed::ContainIntrinsicSize &,
                                                             const BlendingContext &) noexcept;
  };

  template <>
  struct Shape<computed::ContainIntrinsicSize> : VariantShape
  {
  };
}
