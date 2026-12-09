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

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include "Krystal.Web/Css/Color/Computed/Color.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Web/Css/Syntax/Token.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformFunction.hpp"
#include "Krystal.Web/Css/Values/Computed/Number.hpp"
#include "Krystal.Web/Css/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifier.hpp"
#include "Krystal.Web/Css/Values/Modifiers/ValueSeparator.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Variables/VariableData.hpp"

namespace krys::web
{
  class RenderStyle;
}

namespace krys::web::css::computed
{
  /// @brief A registered custom property's value: one of the types its syntax allows.
  struct CustomPropertyValue
  {
    using Kind =
      Variant<css::computed::LengthPercentage<>, css::computed::Length<>, css::computed::Number<>,
              css::computed::Percentage<>, css::computed::Angle<>, css::computed::Time<>,
              css::computed::Resolution<>, css::computed::ImageWrapper, css::computed::Color,
              css::computed::Url, css::CustomIdentifier, CSSOMString, css::computed::TransformFunction>;

    Kind Value;

    template <typename T>
    requires(!SameType<remove_cvref_t<T>, CustomPropertyValue> && Constructible<Kind, T>)
    CustomPropertyValue(T &&value) noexcept : Value {std::forward<T>(value)}
    {
    }

    KRYS_FORWARD_VARIANT_FUNCTIONS(CustomPropertyValue, Value)

    KRYS_NODISCARD bool operator==(const CustomPropertyValue &) const noexcept = default;
  };

  /// @brief A registered custom property's values, for a syntax that has a list of them.
  struct CustomPropertyValueList
  {
    List<CustomPropertyValue> Values;
    css::ValueSeparator Separator;

    KRYS_NODISCARD bool operator==(const CustomPropertyValueList &) const noexcept = default;
  };

  /// @brief The computed value of a custom property: its tokens, or a typed value when it's registered.
  class CustomProperty final : public RefCounted<CustomProperty>
  {
  public:
    // https://drafts.csswg.org/css-variables-2/#guaranteed-invalid
    struct GuaranteedInvalid
    {
      KRYS_NODISCARD constexpr bool operator==(const GuaranteedInvalid &) const noexcept = default;
    };

    using Kind =
      Variant<GuaranteedInvalid, Ref<css::VariableData>, CustomPropertyValue, CustomPropertyValueList>;

  private:
    const CSSOMStringAtom _name;
    const Kind _value;
    mutable RefPtr<css::VariableData> _cachedTokens;

  public:
    KRYS_NODISCARD static Ref<const CustomProperty>
      CreateForGuaranteedInvalid(const CSSOMStringAtom &name) noexcept;

    KRYS_NODISCARD static Ref<const CustomProperty> CreateForVariableData(const CSSOMStringAtom &name,
                                                                          Ref<css::VariableData> &&) noexcept;

    KRYS_NODISCARD static Ref<const CustomProperty> CreateForValue(const CSSOMStringAtom &name,
                                                                   CustomPropertyValue &&) noexcept;

    KRYS_NODISCARD static Ref<const CustomProperty> CreateForValueList(const CSSOMStringAtom &name,
                                                                       CustomPropertyValueList &&) noexcept;

    KRYS_NODISCARD const CSSOMStringAtom &GetName() const noexcept
    {
      return _name;
    }

    KRYS_NODISCARD const Kind &GetValue() const noexcept
    {
      return _value;
    }

    KRYS_NODISCARD const List<css::Token> &Tokens() const noexcept;

    KRYS_NODISCARD bool IsGuaranteedInvalid() const noexcept;

    KRYS_NODISCARD bool IsVariableData() const noexcept;

    KRYS_NODISCARD bool IsValue() const noexcept;

    KRYS_NODISCARD bool IsValueList() const noexcept;

    KRYS_NODISCARD bool IsAnimatable() const noexcept;

    KRYS_NODISCARD bool operator==(const CustomProperty &) const noexcept;

    KRYS_NODISCARD CSSOMString PropertyValueSerialisation(const RenderStyle &) const noexcept;

    void PropertyValueSerialisation(StringBuilder &, const RenderStyle &) const noexcept;

  private:
    CustomProperty(CSSOMStringAtom name, Kind &&value) noexcept
        : _name(krys::move(name)), _value(krys::move(value))
    {
    }

    KRYS_NODISCARD CSSOMString PropertyValueSerialisationForTokenization(const RenderStyle &) const noexcept;

    void PropertyValueSerialisationForTokenization(StringBuilder &, const RenderStyle &) const noexcept;
  };

  inline Ref<const CustomProperty>
    CustomProperty::CreateForGuaranteedInvalid(const CSSOMStringAtom &name) noexcept
  {
    return AdoptRef(*new CustomProperty(name, Kind {GuaranteedInvalid {}}));
  }

  inline Ref<const CustomProperty>
    CustomProperty::CreateForVariableData(const CSSOMStringAtom &name,
                                          Ref<css::VariableData> &&value) noexcept
  {
    return AdoptRef(
      *new CustomProperty(name, Kind {std::in_place_type<Ref<css::VariableData>>, krys::move(value)}));
  }

  inline Ref<const CustomProperty> CustomProperty::CreateForValue(const CSSOMStringAtom &name,
                                                                  CustomPropertyValue &&value) noexcept
  {
    return AdoptRef(
      *new CustomProperty(name, Kind {std::in_place_type<CustomPropertyValue>, krys::move(value)}));
  }

  inline Ref<const CustomProperty>
    CustomProperty::CreateForValueList(const CSSOMStringAtom &name,
                                       CustomPropertyValueList &&valueList) noexcept
  {
    return AdoptRef(
      *new CustomProperty(name, Kind {std::in_place_type<CustomPropertyValueList>, krys::move(valueList)}));
  }

  inline bool CustomProperty::IsGuaranteedInvalid() const noexcept
  {
    return std::holds_alternative<GuaranteedInvalid>(_value);
  }

  inline bool CustomProperty::IsVariableData() const noexcept
  {
    return std::holds_alternative<Ref<css::VariableData>>(_value);
  }

  inline bool CustomProperty::IsValue() const noexcept
  {
    return std::holds_alternative<CustomPropertyValue>(_value);
  }

  inline bool CustomProperty::IsValueList() const noexcept
  {
    return std::holds_alternative<CustomPropertyValueList>(_value);
  }

  inline bool CustomProperty::IsAnimatable() const noexcept
  {
    return std::holds_alternative<CustomPropertyValue>(_value)
           || std::holds_alternative<CustomPropertyValueList>(_value);
  }
}

namespace krys::web::css::lerp
{
  struct Context;
}

namespace krys::web::css::traits
{
  /// @brief Values of the same type blend if the type does: numbers, transform functions, and colours unless
  /// both are `currentcolor`. The rest are discrete.
  // https://drafts.css-houdini.org/css-properties-values-api-1/#animation-behavior-of-custom-properties
  template <>
  struct Blend<computed::CustomPropertyValue>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::CustomPropertyValue &from,
                                        const computed::CustomPropertyValue &to) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::CustomPropertyValue &from,
                                                    const computed::CustomPropertyValue &to) noexcept;

    KRYS_NODISCARD computed::CustomPropertyValue operator()(const computed::CustomPropertyValue &from,
                                                            const computed::CustomPropertyValue &to,
                                                            const lerp::Context &context) noexcept;
  };

  /// @brief Lists blend item by item, so they need the same length, except lists of transform functions,
  /// which blend as a `transform` does.
  template <>
  struct Blend<computed::CustomPropertyValueList>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::CustomPropertyValueList &from,
                                        const computed::CustomPropertyValueList &to) noexcept;

    KRYS_NODISCARD static bool
      RequiresInterpolationForAccumulativeIteration(const computed::CustomPropertyValueList &from,
                                                    const computed::CustomPropertyValueList &to) noexcept;

    KRYS_NODISCARD computed::CustomPropertyValueList operator()(const computed::CustomPropertyValueList &from,
                                                                const computed::CustomPropertyValueList &to,
                                                                const lerp::Context &context) noexcept;
  };
}
