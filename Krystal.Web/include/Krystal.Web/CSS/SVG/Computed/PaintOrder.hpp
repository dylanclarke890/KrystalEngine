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
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"

namespace krys::web::css::specified
{
  struct PaintOrder;
}

namespace krys::web::css::computed
{
  enum class PaintType : uint8
  {
    Fill,
    Stroke,
    Markers,
  };

  /// @see https://svgwg.org/svg2-draft/painting.html#PaintOrderProperty
  // NOTE: A `css::SpaceSeparated<EnumSet<T>>` cannot be used here as the order of the
  // values is relevant to the interpretation and serialization.
  struct PaintOrder
  {
    /// @brief What `ToRaw` gives and `FromRaw` takes.
    using RawType = uint8;

    using value_type = std::span<const PaintType, 3>::value_type;
    using iterator = std::span<const PaintType, 3>::iterator;

    constexpr PaintOrder(keywords::Normal) noexcept
    {
    }

    constexpr PaintOrder(keywords::Fill) noexcept : _type {Type::FillStrokeMarkers}
    {
    }

    constexpr PaintOrder(keywords::Fill, keywords::Markers) noexcept : _type {Type::FillMarkersStroke}
    {
    }

    constexpr PaintOrder(keywords::Stroke) noexcept : _type {Type::StrokeFillMarkers}
    {
    }

    constexpr PaintOrder(keywords::Stroke, keywords::Markers) noexcept : _type {Type::StrokeMarkersFill}
    {
    }

    constexpr PaintOrder(keywords::Markers) noexcept : _type {Type::MarkersFillStroke}
    {
    }

    constexpr PaintOrder(keywords::Markers, keywords::Stroke) noexcept : _type {Type::MarkersStrokeFill}
    {
    }

    KRYS_NODISCARD constexpr bool IsNormal() const noexcept
    {
      return _type == Type::Normal;
    }

    template <typename... F>
    constexpr decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      switch (_type)
      {
        case Type::Normal:            return visitor(keywords::Normal {});
        case Type::FillStrokeMarkers: return visitor(keywords::Fill {});
        case Type::FillMarkersStroke:
          return visitor(css::CreateSpaceSeparated(keywords::Fill {}, keywords::Markers {}));
        case Type::StrokeFillMarkers: return visitor(keywords::Stroke {});
        case Type::StrokeMarkersFill:
          return visitor(css::CreateSpaceSeparated(keywords::Stroke {}, keywords::Markers {}));
        case Type::MarkersFillStroke: return visitor(keywords::Markers {});
        case Type::MarkersStrokeFill:
          return visitor(css::CreateSpaceSeparated(keywords::Markers {}, keywords::Stroke {}));
      }
      krys_unreachable();
    }

    KRYS_NODISCARD std::span<const PaintType, 3> PaintTypes() const noexcept;

    KRYS_NODISCARD iterator begin() const noexcept
    {
      return PaintTypes().begin();
    }

    KRYS_NODISCARD iterator end() const noexcept
    {
      return PaintTypes().end();
    }

    KRYS_NODISCARD constexpr bool operator==(const PaintOrder &) const noexcept = default;

    // NOTE: The Type is exposed only to allow efficient storage using a bitfield.
    enum class Type : uint8
    {
      Normal,
      FillStrokeMarkers,
      FillMarkersStroke,
      StrokeFillMarkers,
      StrokeMarkersFill,
      MarkersFillStroke,
      MarkersStrokeFill,
    };

    constexpr PaintOrder(Type type) noexcept : _type {type}
    {
    }

    KRYS_NODISCARD constexpr Type GetType() const noexcept
    {
      return _type;
    }

    KRYS_NODISCARD constexpr static PaintOrder FromRaw(std::underlying_type_t<Type> rawValue) noexcept
    {
      return PaintOrder {static_cast<Type>(rawValue)};
    }

    KRYS_NODISCARD constexpr uint8 ToRaw() const noexcept
    {
      return ToUnderlying(_type);
    }

  private:
    Type _type {Type::Normal};
  };

  KRYS_NODISCARD constexpr PaintOrder InitialPaintOrder() noexcept
  {
    return keywords::Normal {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::PaintOrder>
  {
    KRYS_NODISCARD computed::PaintOrder operator()(const specified::PaintOrder &) noexcept;
  };

  template <>
  struct Shape<computed::PaintOrder> : VariantShape
  {
  };
}
