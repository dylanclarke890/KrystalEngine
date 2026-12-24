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
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/SerialiseSeparated.hpp"

namespace krys::web::css::specified
{
  struct SVGPaint;
}

namespace krys::web::css::computed
{
  /// @see https://svgwg.org/svg2-draft/painting.html#SpecifyingPaint
  struct SVGPaint
  {
    struct UrlNone
    {
      computed::Url Url;
      keywords::None None;

      KRYS_NODISCARD bool operator==(const UrlNone &) const noexcept = default;
    };

    struct UrlColor
    {
      computed::Url Url;
      computed::Color Color;

      KRYS_NODISCARD bool operator==(const UrlColor &) const noexcept = default;
    };

    SVGPaint(keywords::None) noexcept : _type {Type::None}
    {
    }

    SVGPaint(computed::Color &&value) noexcept : _type {Type::Color}, _color {krys::move(value)}
    {
    }

    SVGPaint(computed::Url &&value) noexcept : _type {Type::Url}, _url {krys::move(value)}
    {
    }

    SVGPaint(UrlNone &&value) noexcept : _type {Type::UrlNone}, _url {krys::move(value.Url)}
    {
    }

    SVGPaint(UrlColor &&value) noexcept
        : _type {Type::UrlColor}, _url {krys::move(value.Url)}, _color {krys::move(value.Color)}
    {
    }

    SVGPaint(keywords::ContextFill) noexcept : _type {Type::ContextFill}
    {
    }

    SVGPaint(keywords::ContextStroke) noexcept : _type {Type::ContextStroke}
    {
    }

    // Convenience constructors for common named colors supported by Color.
    SVGPaint(keywords::Currentcolor keyword) noexcept : SVGPaint {computed::Color {keyword}}
    {
    }

    SVGPaint(keywords::Transparent keyword) noexcept : SVGPaint {computed::Color {keyword}}
    {
    }

    SVGPaint(keywords::Black keyword) noexcept : SVGPaint {computed::Color {keyword}}
    {
    }

    SVGPaint(keywords::White keyword) noexcept : SVGPaint {computed::Color {keyword}}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return _type == Type::None;
    }

    KRYS_NODISCARD bool IsColor() const noexcept
    {
      return _type == Type::Color;
    }

    KRYS_NODISCARD bool IsUrl() const noexcept
    {
      return _type == Type::Url;
    }

    KRYS_NODISCARD bool IsUrlNone() const noexcept
    {
      return _type == Type::UrlNone;
    }

    KRYS_NODISCARD bool IsUrlColor() const noexcept
    {
      return _type == Type::UrlColor;
    }

    KRYS_NODISCARD bool IsContextFill() const noexcept
    {
      return _type == Type::ContextFill;
    }

    KRYS_NODISCARD bool IsContextStroke() const noexcept
    {
      return _type == Type::ContextStroke;
    }

    /// @brief Whether it's the paint of the context element: the `<use>` or the shape with markers that
    /// what's painted is drawn for.
    KRYS_NODISCARD bool IsContext() const noexcept
    {
      return IsContextFill() || IsContextStroke();
    }

    KRYS_NODISCARD bool HasColor() const noexcept
    {
      return IsColor() || IsUrlColor();
    }

    KRYS_NODISCARD bool HasUrl() const noexcept
    {
      return IsUrl() || IsUrlNone() || IsUrlColor();
    }

    KRYS_NODISCARD Maybe<computed::Color> TryColor() const noexcept
    {
      return IsColor() ? Maybe(_color) : null;
    }

    KRYS_NODISCARD Maybe<computed::Url> TryUrl() const noexcept
    {
      return IsUrl() ? Maybe(_url) : null;
    }

    KRYS_NODISCARD Maybe<UrlNone> TryUrlNone() const noexcept
    {
      return IsUrlNone() ? Maybe(UrlNone {_url, keywords::None {}}) : null;
    }

    KRYS_NODISCARD Maybe<UrlColor> TryUrlColor() const noexcept
    {
      return IsUrlColor() ? Maybe(UrlColor {_url, _color}) : null;
    }

    KRYS_NODISCARD Maybe<computed::Color> TryAnyColor() const noexcept
    {
      return HasColor() ? Maybe(_color) : null;
    }

    KRYS_NODISCARD Maybe<computed::Url> TryAnyUrl() const noexcept
    {
      return HasUrl() ? Maybe(_url) : null;
    }

    KRYS_NODISCARD const computed::Color &ColorDisregardingType() const noexcept
    {
      return _color;
    }

    KRYS_NODISCARD const computed::Url &UrlDisregardingType() const noexcept
    {
      return _url;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      switch (_type)
      {
        case Type::None:          return visitor(keywords::None {});
        case Type::Color:         return visitor(_color);
        case Type::Url:           return visitor(_url);
        case Type::UrlNone:       return visitor(UrlNone {_url, keywords::None {}});
        case Type::UrlColor:      return visitor(UrlColor {_url, _color});
        case Type::ContextFill:   return visitor(keywords::ContextFill {});
        case Type::ContextStroke: return visitor(keywords::ContextStroke {});
      }
      krys_unreachable();
    }

    KRYS_NODISCARD bool operator==(const SVGPaint &) const noexcept = default;

    KRYS_NODISCARD bool HasSameType(const SVGPaint &other) const noexcept
    {
      return _type == other._type;
    }

  private:
    enum class Type : uint8
    {
      None,
      Color,
      Url,
      UrlNone,
      UrlColor,
      ContextFill,
      ContextStroke,
    };

    Type _type;
    computed::Url _url {.Resolved = {}, .Modifiers = {}};
    computed::Color _color {Colour {}};
  };

  KRYS_NODISCARD bool ContainsCurrentColor(const computed::SVGPaint &) noexcept;

  KRYS_NODISCARD inline SVGPaint InitialFill() noexcept
  {
    return keywords::Black {};
  }

  KRYS_NODISCARD inline SVGPaint InitialStroke() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::SVGPaint::UrlNone> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Serialise<computed::SVGPaint::UrlColor> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct ToComputed<computed::SVGPaint>
  {
    KRYS_NODISCARD computed::SVGPaint operator()(const specified::SVGPaint &, ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::SVGPaint>
  {
    KRYS_NODISCARD static bool Equals(const computed::SVGPaint &, const computed::SVGPaint &,
                                      const lerp::Context &) noexcept;

    KRYS_NODISCARD static bool CanBlend(const computed::SVGPaint &, const computed::SVGPaint &) noexcept;

    KRYS_NODISCARD computed::SVGPaint operator()(const computed::SVGPaint &, const computed::SVGPaint &,
                                                 const lerp::Context &) noexcept;
  };

  template <>
  struct Shape<computed::SVGPaint::UrlNone>
      : TupleShape<&computed::SVGPaint::UrlNone::Url, &computed::SVGPaint::UrlNone::None>
  {
  };

  template <>
  struct Shape<computed::SVGPaint::UrlColor>
      : TupleShape<&computed::SVGPaint::UrlColor::Url, &computed::SVGPaint::UrlColor::Color>
  {
  };

  template <>
  struct Shape<computed::SVGPaint> : VariantShape
  {
  };
}
