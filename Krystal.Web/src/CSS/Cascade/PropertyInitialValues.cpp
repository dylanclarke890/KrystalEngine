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

#include "Krystal.Web/CSS/Cascade/PropertyInitialValues.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Web/CSS/Backgrounds/Specified/BackgroundSize.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderImageOutset.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderImageRepeat.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderImageSlice.hpp"
#include "Krystal.Web/CSS/Borders/Specified/BorderImageWidth.hpp"
#include "Krystal.Web/CSS/Grid/Specified/GridTrackSizes.hpp"
#include "Krystal.Web/CSS/Masking/Specified/MaskSize.hpp"
#include "Krystal.Web/CSS/Motion/Specified/OffsetRotate.hpp"
#include "Krystal.Web/CSS/Properties/Specified/InitialValues.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/SingleViewTimelineInset.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD bool IsNumber(const Property &property, double expected, UnitType unit) noexcept
    {
      auto number = property.Number();
      return number && !number->Calc && number->Unit == unit && number->Value == expected;
    }

    /// @brief Whether @p property declares @p expected.
    template <typename T>
    KRYS_NODISCARD bool IsEqualTo(const Property &property, const T &expected) noexcept
    {
      const auto *value = property.TryGet<T>();
      return value && *value == expected;
    }
  }

  bool HasInitialValue(const Property &property) noexcept
  {
    if (property.IsImplicitInitial())
    {
      return true;
    }

    auto longhand = property.Id();
    switch (longhand)
    {
      case PropertyId::BackgroundPositionX:
      case PropertyId::BackgroundPositionY:
      case PropertyId::InternalMaskPositionX:
      case PropertyId::InternalMaskPositionY:
      {
        return property.CssText() == InitialValueTextForLonghand(longhand);
      }
      case PropertyId::ViewTimelineInset:
      {
        if (IsEqualTo(property, CommaSeparated<SmallList<specified::SingleViewTimelineInset, 0>> {
                                  specified::SingleViewTimelineInset {keywords::Auto {}, null}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::GridAutoColumns:
      case PropertyId::GridAutoRows:
      {
        if (IsEqualTo(property, specified::GridTrackSizes {specified::GridTrackSize {
                                  specified::GridTrackBreadth {keywords::Auto {}}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BackgroundSize:
      {
        if (IsEqualTo(property, CommaSeparated<SmallList<specified::BackgroundSize, 0>> {
                                  specified::BackgroundSize {specified::BackgroundSizeLengths {
                                    specified::BackgroundSizeLength {keywords::Auto {}},
                                    specified::BackgroundSizeLength {keywords::Auto {}}}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::MaskSize:
      {
        if (IsEqualTo(property, CommaSeparated<SmallList<specified::MaskSize, 0>> {
                                  specified::MaskSize {{specified::BackgroundSizeLengths {
                                    specified::BackgroundSizeLength {keywords::Auto {}},
                                    specified::BackgroundSizeLength {keywords::Auto {}}}}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BorderImageOutset:
      case PropertyId::MaskBorderOutset:
      {
        if (IsEqualTo(property,
                      specified::BorderImageOutset {{specified::Number<NonNegative> {0_css_number}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BorderImageRepeat:
      case PropertyId::MaskBorderRepeat:
      {
        if (IsEqualTo(property, specified::BorderImageRepeat {{keywords::Stretch {}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BorderImageSlice:
      {
        if (IsEqualTo(property, specified::BorderImageSlice {
                                  {specified::BorderImageSliceValue {
                                    specified::Percentage<NonNegative> {100_css_percentage}}},
                                  null}))
        {
          return true;
        }
        break;
      }
      case PropertyId::BorderImageWidth:
      {
        if (IsEqualTo(property,
                      specified::BorderImageWidth {{specified::Number<NonNegative> {1_css_number}}}))
        {
          return true;
        }
        break;
      }
      case PropertyId::OffsetRotate:
      {
        // The initial value, `auto`, with no angle or a zero one.
        if (const auto *rotate = property.TryGet<specified::OffsetRotate>())
        {
          const auto &modifier = rotate->Get<specified::OffsetRotateModifier>();
          const auto &angle = rotate->Get<specified::Angle<>>();
          if (modifier && HoldsAlternative<keywords::Auto>(*modifier) && (!angle || angle->IsKnownZero()))
          {
            return true;
          }
        }
        break;
      }
      case PropertyId::MaskBorderSlice:
      {
        if (IsEqualTo(
              property,
              specified::BorderImageSlice {
                {specified::BorderImageSliceValue {specified::Number<NonNegative> {0_css_number}}}, null}))
        {
          return true;
        }
        break;
      }
      case PropertyId::MaskBorderWidth:
      {
        if (IsEqualTo(property, specified::BorderImageWidth {{keywords::Auto {}}}))
        {
          return true;
        }
        break;
      }
      default: break;
    }

    return SwitchOn(
      specified::InitialValueForLonghand(longhand), [&](KeywordId initialValue)
      { return property.KeywordId() == initialValue; }, [&](specified::InitialNumericValue initialValue)
      { return IsNumber(property, initialValue.Number, initialValue.Type); });
  }

  CSSOMStringView InitialValueTextForLonghand(PropertyId longhand) noexcept
  {
    return SwitchOn(
      specified::InitialValueForLonghand(longhand), [](KeywordId value) { return ToString(value); },
      [](specified::InitialNumericValue initialValue) -> CSSOMStringView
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

  KeywordId InitialKeywordIdForLonghand(PropertyId longhand) noexcept
  {
    return SwitchOn(
      specified::InitialValueForLonghand(longhand), [](KeywordId value) { return value; },
      [](specified::InitialNumericValue) { return KeywordId::Invalid; });
  }
}
