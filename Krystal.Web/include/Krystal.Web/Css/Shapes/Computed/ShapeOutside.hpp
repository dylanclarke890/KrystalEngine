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

#include "Krystal.Web/Css/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Web/Css/Shapes/Computed/BasicShape.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/Css/Values/Traits/TupleLike.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::specified
{
  struct ShapeOutside;
}

namespace krys::web::css::computed
{
  // <'shape-outside'> = none | [ <basic-shape> || <shape-box> ] | <image>
  // https://drafts.csswg.org/css-shapes-1/#propdef-shape-outside
  struct ShapeOutside
  {
    using Shape = BasicShape;
    using ShapeBox = css::computed::GeometryBox;

    struct ShapeAndShapeBox
    {
      computed::BasicShape Shape;
      ShapeBox Box;

      KRYS_NODISCARD bool operator==(const ShapeAndShapeBox &) const noexcept = default;
    };

    struct Image
    {
      computed::ImageWrapper Value;

      KRYS_NODISCARD bool IsValid() const noexcept;

      KRYS_NODISCARD bool operator==(const Image &) const noexcept = default;
    };

    ShapeOutside(keywords::None) noexcept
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
        return visitor(keywords::None {});
      }

      return krys::SwitchOn(
        _value->Contents, [&](const Shape &shape) { return visitor(shape); },
        [&](const ShapeBox &box) { return visitor(box); }, [&](const ShapeAndShapeBox &shapeAndShapeBox)
        { return visitor(shapeAndShapeBox); }, [&](const Image &image) { return visitor(image); });
    }

    const computed::BasicShape *GetShape() const
    {
      RefPtr value = _value;
      return value ? value->GetShape() : nullptr;
    }

    KRYS_NODISCARD css::computed::GeometryBox EffectiveCSSBox() const noexcept
    {
      RefPtr value = _value;
      return value ? value->EffectiveCSSBox() : css::computed::GeometryBox::BoxMissing;
    }

    KRYS_NODISCARD RefPtr<StyleImage> GetImage() const noexcept
    {
      RefPtr value = _value;
      return value ? value->GetImage() : nullptr;
    }

    bool operator==(const computed::ShapeOutside &other) const noexcept
    {
      return ArePointingToEqualData(_value, other._value);
    }

  private:
    friend struct traits::Blend<computed::ShapeOutside>;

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

      inline const computed::BasicShape *GetShape() const;

      KRYS_NODISCARD inline css::computed::GeometryBox EffectiveCSSBox() const noexcept;

      KRYS_NODISCARD inline RefPtr<StyleImage> GetImage() const noexcept;

      bool operator==(const Value &other) const noexcept
      {
        return Contents == other.Contents;
      }

      Kind Contents;
    };

    RefPtr<Value> _value;
  };

  KRYS_DEFINE_TYPE_WRAPPER_GET(computed::ShapeOutside::Image, Value);

  template <size_t I>
  const auto &get(const computed::ShapeOutside::ShapeAndShapeBox &value)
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

  inline const computed::BasicShape *computed::ShapeOutside::Value::GetShape() const
  {
    return krys::SwitchOn(
      Contents,
      [](const computed::ShapeOutside::Shape &shape) -> const computed::BasicShape * { return &shape; },
      [](const computed::ShapeOutside::ShapeBox &) -> const computed::BasicShape * { return nullptr; },
      [](const computed::ShapeOutside::ShapeAndShapeBox &shapeAndShapeBox) -> const computed::BasicShape *
      { return &shapeAndShapeBox.Shape; },
      [](const computed::ShapeOutside::Image &) -> const computed::BasicShape * { return nullptr; });
  }

  inline RefPtr<StyleImage> computed::ShapeOutside::Value::GetImage() const noexcept
  {
    return krys::SwitchOn(
      Contents, [](const computed::ShapeOutside::Shape &) -> RefPtr<StyleImage> { return nullptr; },
      [](const computed::ShapeOutside::ShapeBox &) -> RefPtr<StyleImage> { return nullptr; },
      [](const computed::ShapeOutside::ShapeAndShapeBox &) -> RefPtr<StyleImage> { return nullptr; },
      [](const computed::ShapeOutside::Image &image) -> RefPtr<StyleImage> { return image.Value.Value; });
  }

  css::computed::GeometryBox computed::ShapeOutside::Value::EffectiveCSSBox() const noexcept
  {
    return krys::SwitchOn(
      Contents, [](const computed::ShapeOutside::Shape &) { return css::computed::GeometryBox::MarginBox; },
      [](const computed::ShapeOutside::ShapeBox &box)
      { return box == css::computed::GeometryBox::BoxMissing ? css::computed::GeometryBox::MarginBox : box; },
      [](const computed::ShapeOutside::ShapeAndShapeBox &shapeAndShapeBox)
      {
        return shapeAndShapeBox.Box == css::computed::GeometryBox::BoxMissing
                 ? css::computed::GeometryBox::MarginBox
                 : shapeAndShapeBox.Box;
      },
      [](const computed::ShapeOutside::Image &) { return css::computed::GeometryBox::ContentBox; });
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::ShapeOutside::ShapeAndShapeBox> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct ToComputed<computed::ShapeOutside>
  {
    KRYS_NODISCARD computed::ShapeOutside operator()(const specified::ShapeOutside &,
                                                     const StyleBuilderState &) noexcept;
  };

  template <>
  struct Blend<computed::ShapeOutside>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::ShapeOutside &,
                                        const computed::ShapeOutside &) noexcept;

    KRYS_NODISCARD computed::ShapeOutside operator()(const computed::ShapeOutside &,
                                                     const computed::ShapeOutside &,
                                                     const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE(krys::web::css::computed::ShapeOutside::ShapeAndShapeBox, 2)
KRYS_DEFINE_TUPLE_LIKE_CONFORMANCE_FOR_TYPE_WRAPPER(krys::web::css::computed::ShapeOutside::Image);
KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ShapeOutside)
