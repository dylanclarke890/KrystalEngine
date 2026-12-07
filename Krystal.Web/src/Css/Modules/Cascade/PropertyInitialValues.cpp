/*
 * Copyright (C) 2023-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2024-2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Css/Modules/Cascade/PropertyInitialValues.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/Css/Modules/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/Css/Modules/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/Css/Modules/Motion/Specified/OffsetRotate.hpp"
#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/ViewTimelineInsetItem.hpp"
#include "Krystal.Web/Css/Properties/InitialValues.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD bool IsNumber(const PrimitiveValue &value, double number, UnitType type) noexcept
    {
      return value.Unit() == type && !value.IsCalc()
             && value.ResolveWithoutConversionData<double>() == number;
    }

    KRYS_NODISCARD bool IsNumber(const PrimitiveValue *value, double number, UnitType type) noexcept
    {
      return value && IsNumber(*value, number, type);
    }

    KRYS_NODISCARD bool IsNumber(const Value &value, double number, UnitType type) noexcept
    {
      return IsNumber(value.AsPrimitive().get(), number, type);
    }

    /// @brief Whether @p value is a typed value holding @p expected.
    template <typename T>
    KRYS_NODISCARD bool IsTypedValueEqualTo(const Value &value, const T &expected) noexcept
    {
      auto *typedValue = DynamicDowncast<TypedValue<T>>(value);
      return typedValue && typedValue->Get() == expected;
    }
  }

  bool IsInitialValueForLonghand(PropertyId longhand, const Value &value) noexcept
  {
    if (value.IsImplicitInitialValue())
    {
      return true;
    }

    // A list is initial if its only item is.
    if (const auto *typed = DynamicDowncast<TypedValueBase>(value); typed && typed->IsList())
    {
      return typed->ItemCount() == 1 && IsInitialValueForLonghand(longhand, *typed->Item(0));
    }

    switch (longhand)
    {
      case PropertyId::BackgroundPositionX:
      case PropertyId::BackgroundPositionY:
      case PropertyId::InternalMaskPositionX:
      case PropertyId::InternalMaskPositionY:
      {
        return value.CssText(DefaultSerialisationContext()) == InitialValueTextForLonghand(longhand);
      }
      case PropertyId::ViewTimelineInset:
      {
        if (IsTypedValueEqualTo(value, css::specified::ViewTimelineInsetItem {.Start = keywords::Auto {}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::GridAutoColumns:
      case PropertyId::GridAutoRows:
      {
        if (IsTypedValueEqualTo(value, css::specified::GridTrackSizes {css::specified::GridTrackSize {
                                         css::specified::GridTrackBreadth {keywords::Auto {}}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BackgroundSize:
      case PropertyId::MaskSize:
      {
        if (IsTypedValueEqualTo(value, css::specified::BackgroundSize {css::specified::BackgroundSizeLengths {
                                         .Width = css::specified::BackgroundSizeLength {keywords::Auto {}}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BorderImageOutset:
      case PropertyId::MaskBorderOutset:
      {
        if (IsTypedValueEqualTo(value, css::specified::BorderImageOutset {
                                         {css::specified::Number<NonNegative, float> {0_css_number}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BorderImageRepeat:
      case PropertyId::MaskBorderRepeat:
      {
        if (IsTypedValueEqualTo(value, css::specified::BorderImageRepeat {{keywords::Stretch {}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BorderImageSlice:
      {
        if (IsTypedValueEqualTo(value,
                                css::specified::BorderImageSlice {
                                  {css::specified::Percentage<NonNegative, float> {100_css_percentage}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BorderImageWidth:
      {
        if (IsTypedValueEqualTo(value, css::specified::BorderImageWidth {
                                         {css::specified::Number<NonNegative, float> {1_css_number}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::OffsetRotate:
      {
        if (auto *rotateValue = DynamicDowncast<TypedValue<css::specified::OffsetRotate>>(value))
        {
          if (rotateValue->Get().IsInitial())
          {
            return true;
          }
        }
        break;
      }
      case PropertyId::MaskBorderSlice:
      {
        if (IsTypedValueEqualTo(value, css::specified::BorderImageSlice {
                                         {css::specified::Number<NonNegative, float> {0_css_number}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::MaskBorderWidth:
      {
        if (IsTypedValueEqualTo(value, css::specified::BorderImageWidth {{keywords::Auto {}}}))
        {
          return true;
        }
        break;
      }
      default: break;
    }

    return SwitchOn(
      InitialValueForLonghand(longhand), [&](ValueId initialValue)
      { return value.ValueId() == initialValue; }, [&](InitialNumericValue initialValue)
      { return IsNumber(value, initialValue.Number, initialValue.Type); });
  }

  CSSOMStringView InitialValueTextForLonghand(PropertyId longhand) noexcept
  {
    return SwitchOn(
      InitialValueForLonghand(longhand), [](ValueId value) { return ToString(value); },
      [](InitialNumericValue initialValue) -> CSSOMStringView
      {
        switch (initialValue.Type)
        {
          case UnitType::Number:
          {
            if (initialValue.Number == 0.0)
            {
              return u8"0";
            }
            if (initialValue.Number == 1.0)
            {
              return u8"1";
            }
            if (initialValue.Number == 2.0)
            {
              return u8"2";
            }
            if (initialValue.Number == 4.0)
            {
              return u8"4";
            }
            if (initialValue.Number == 8.0)
            {
              return u8"8";
            }
            break;
          }
          case UnitType::Percentage:
          {
            if (initialValue.Number == 0.0)
            {
              return u8"0%";
            }
            if (initialValue.Number == 50.0)
            {
              return u8"50%";
            }
            if (initialValue.Number == 100.0)
            {
              return u8"100%";
            }
            break;
          }
          case UnitType::px:
          {
            if (initialValue.Number == 0.0)
            {
              return u8"0px";
            }
            if (initialValue.Number == 1.0)
            {
              return u8"1px";
            }
            break;
          }
          case UnitType::s:
          {
            if (initialValue.Number == 0.0)
            {
              return u8"0s";
            }
            break;
          }
          case UnitType::deg:
          {
            if (initialValue.Number == 0.0)
            {
              return u8"0deg";
            }
            break;
          }
          default: break;
        }

        krys_debug_assert_msg(false, "unexpected initial value");
        return u8"";
      });
  }

  ValueId InitialValueIdForLonghand(PropertyId longhand) noexcept
  {
    return SwitchOn(
      InitialValueForLonghand(longhand), [](ValueId value) { return value; },
      [](InitialNumericValue) { return ValueId::Invalid; });
  }
}
