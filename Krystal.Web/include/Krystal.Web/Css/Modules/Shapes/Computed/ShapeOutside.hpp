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

#include "Krystal.Web/Css/Modules/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Web/Css/Modules/Shapes/Computed/BasicShape.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::css::computed
{
  // <'shape-outside'> = none | [ <basic-shape> || <shape-box> ] | <image>
  // https://www.w3.org/TR/css-shapes/#propdef-shape-outside
  struct ShapeOutside
  {
    using Shape = BasicShape;
    using ShapeBox = CSSBoxType;

    struct ShapeAndShapeBox
    {
      css::computed::BasicShape Shape;
      ShapeBox Box;

      KRYS_NODISCARD bool operator==(const ShapeAndShapeBox &) const noexcept = default;
    };

    struct Image
    {
      css::computed::ImageWrapper Value;

      KRYS_NODISCARD bool IsValid() const noexcept;

      KRYS_NODISCARD bool operator==(const Image &) const noexcept = default;
    };

    ShapeOutside(css::keywords::None) noexcept
    {
    }

    ShapeOutside(Shape &&value) noexcept : _value {Value::Create(krys::move(value))}
    {
    }

    ShapeOutside(ShapeBox &&value) noexcept : _value {Value::Create(krys::move(value))}
    {
    }

    ShapeOutside(ShapeAndShapeBox &&value) noexcept : _value {Value::Create(krys::move(value))}
    {
    }

    ShapeOutside(Image &&value) noexcept : _value {Value::Create(krys::move(value))}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return !_value;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(css::keywords::None {});
      }

      return krys::SwitchOn(
        _value->Contents, [&](const Shape &shape) { return visitor(shape); },
        [&](const ShapeBox &box) { return visitor(box); }, [&](const ShapeAndShapeBox &shapeAndShapeBox)
        { return visitor(shapeAndShapeBox); }, [&](const Image &image) { return visitor(image); });
    }

    const css::computed::BasicShape *GetShape() const
    {
      RefPtr value = _value;
      return value ? value->GetShape() : nullptr;
    }

    KRYS_NODISCARD CSSBoxType EffectiveCSSBox() const noexcept
    {
      RefPtr value = _value;
      return value ? value->EffectiveCSSBox() : CSSBoxType::BoxMissing;
    }

    KRYS_NODISCARD RefPtr<StyleImage> GetImage() const noexcept
    {
      RefPtr value = _value;
      return value ? value->GetImage() : nullptr;
    }

    bool operator==(const css::computed::ShapeOutside &other) const noexcept
    {
      return ArePointingToEqualData(_value, other._value);
    }

  private:
    friend struct style::Blending<css::computed::ShapeOutside>;

    class Value : public RefCounted<Value>
    {
    public:
      using Kind = Variant<Shape, ShapeBox, ShapeAndShapeBox, Image>;

      KRYS_NODISCARD static Ref<Value> Create(Kind &&value) noexcept
      {
        return AdoptRef(*new Value(krys::move(value)));
      }

      explicit Value(Kind &&value) noexcept : Contents {krys::move(value)}
      {
      }

      inline const css::computed::BasicShape *GetShape() const;

      KRYS_NODISCARD inline CSSBoxType EffectiveCSSBox() const noexcept;

      KRYS_NODISCARD inline RefPtr<StyleImage> GetImage() const noexcept;

      bool operator==(const Value &other) const noexcept
      {
        return Contents == other.Contents;
      }

      Kind Contents;
    };

    RefPtr<Value> _value;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(css::computed::ShapeOutside::Image, Value);

  template <size_t I>
  const auto &get(const css::computed::ShapeOutside::ShapeAndShapeBox &value)
  {
    if constexpr (!I)
    {
      return value.Shape;
    }
    else if constexpr (I == 1)
    {
      return value.Box;
    }
  }

  inline const css::computed::BasicShape *css::computed::ShapeOutside::Value::GetShape() const
  {
    return krys::SwitchOn(
      Contents, [](const css::computed::ShapeOutside::Shape &shape) -> const css::computed::BasicShape *
      { return &shape; },
      [](const css::computed::ShapeOutside::ShapeBox &) -> const css::computed::BasicShape *
      { return nullptr; },
      [](const css::computed::ShapeOutside::ShapeAndShapeBox &shapeAndShapeBox)
        -> const css::computed::BasicShape * { return &shapeAndShapeBox.Shape; },
      [](const css::computed::ShapeOutside::Image &) -> const css::computed::BasicShape *
      { return nullptr; });
  }

  inline RefPtr<StyleImage> css::computed::ShapeOutside::Value::GetImage() const noexcept
  {
    return krys::SwitchOn(
      Contents, [](const css::computed::ShapeOutside::Shape &) -> RefPtr<StyleImage> { return nullptr; },
      [](const css::computed::ShapeOutside::ShapeBox &) -> RefPtr<StyleImage> { return nullptr; },
      [](const css::computed::ShapeOutside::ShapeAndShapeBox &) -> RefPtr<StyleImage> { return nullptr; },
      [](const css::computed::ShapeOutside::Image &image) -> RefPtr<StyleImage>
      { return image.Value.Value; });
  }

  CSSBoxType css::computed::ShapeOutside::Value::EffectiveCSSBox() const noexcept
  {
    return krys::SwitchOn(
      Contents, [](const css::computed::ShapeOutside::Shape &) { return CSSBoxType::MarginBox; },
      [](const css::computed::ShapeOutside::ShapeBox &box)
      { return box == CSSBoxType::BoxMissing ? CSSBoxType::MarginBox : box; },
      [](const css::computed::ShapeOutside::ShapeAndShapeBox &shapeAndShapeBox)
      {
        return shapeAndShapeBox.Box == CSSBoxType::BoxMissing ? CSSBoxType::MarginBox : shapeAndShapeBox.Box;
      },
      [](const css::computed::ShapeOutside::Image &) { return CSSBoxType::ContentBox; });
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::ShapeOutside>
  {
    KRYS_NODISCARD css::computed::ShapeOutside operator()(BuilderState &, const css::Value &) noexcept;
  };

  /// @brief The specified value a computed `shape-outside` serialises as, held as a typed value.
  template <>
  struct CSSValueCreation<css::computed::ShapeOutside>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::ShapeOutside &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::ShapeOutside>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::ShapeOutside &,
                                        const css::computed::ShapeOutside &) noexcept;

    KRYS_NODISCARD css::computed::ShapeOutside Blend(const css::computed::ShapeOutside &,
                                                     const css::computed::ShapeOutside &,
                                                     const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_SPACE_SEPARATED_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::ShapeOutside::ShapeAndShapeBox,
                                                   2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::ShapeOutside::Image);
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ShapeOutside)
