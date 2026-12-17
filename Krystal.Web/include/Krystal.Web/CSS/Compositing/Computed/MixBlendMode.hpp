#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Paint/BlendMode.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/compositing-2/#propdef-mix-blend-mode
  enum class MixBlendMode : uint8
  {
    Normal,
    Multiply,
    Screen,
    Darken,
    Lighten,
    Overlay,
    ColorDodge,
    ColorBurn,
    HardLight,
    SoftLight,
    Difference,
    Exclusion,
    Hue,
    Saturation,
    Color,
    Luminosity,
    PlusLighter,
  };

  consteval MixBlendMode MaxEnumValue(MixBlendMode) noexcept
  {
    return MixBlendMode::PlusLighter;
  }

  consteval auto EnumKeywords(MixBlendMode) noexcept
  {
    return KeywordTable<MixBlendMode>({
      {MixBlendMode::Normal, KeywordId::Normal},
      {MixBlendMode::Multiply, KeywordId::Multiply},
      {MixBlendMode::Screen, KeywordId::Screen},
      {MixBlendMode::Darken, KeywordId::Darken},
      {MixBlendMode::Lighten, KeywordId::Lighten},
      {MixBlendMode::Overlay, KeywordId::Overlay},
      {MixBlendMode::ColorDodge, KeywordId::ColorDodge},
      {MixBlendMode::ColorBurn, KeywordId::ColorBurn},
      {MixBlendMode::HardLight, KeywordId::HardLight},
      {MixBlendMode::SoftLight, KeywordId::SoftLight},
      {MixBlendMode::Difference, KeywordId::Difference},
      {MixBlendMode::Exclusion, KeywordId::Exclusion},
      {MixBlendMode::Hue, KeywordId::Hue},
      {MixBlendMode::Saturation, KeywordId::Saturation},
      {MixBlendMode::Color, KeywordId::Color},
      {MixBlendMode::Luminosity, KeywordId::Luminosity},
      {MixBlendMode::PlusLighter, KeywordId::PlusLighter},
    });
  }

  KRYS_NODISCARD constexpr MixBlendMode InitialMixBlendMode() noexcept
  {
    return MixBlendMode::Normal;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::MixBlendMode>
  {
    KRYS_NODISCARD constexpr krys::BlendMode operator()(computed::MixBlendMode value) const noexcept
    {
      switch (value)
      {
        case computed::MixBlendMode::Normal:      return krys::BlendMode::Normal;
        case computed::MixBlendMode::Multiply:    return krys::BlendMode::Multiply;
        case computed::MixBlendMode::Screen:      return krys::BlendMode::Screen;
        case computed::MixBlendMode::Darken:      return krys::BlendMode::Darken;
        case computed::MixBlendMode::Lighten:     return krys::BlendMode::Lighten;
        case computed::MixBlendMode::Overlay:     return krys::BlendMode::Overlay;
        case computed::MixBlendMode::ColorDodge:  return krys::BlendMode::ColorDodge;
        case computed::MixBlendMode::ColorBurn:   return krys::BlendMode::ColorBurn;
        case computed::MixBlendMode::HardLight:   return krys::BlendMode::HardLight;
        case computed::MixBlendMode::SoftLight:   return krys::BlendMode::SoftLight;
        case computed::MixBlendMode::Difference:  return krys::BlendMode::Difference;
        case computed::MixBlendMode::Exclusion:   return krys::BlendMode::Exclusion;
        case computed::MixBlendMode::Hue:         return krys::BlendMode::Hue;
        case computed::MixBlendMode::Saturation:  return krys::BlendMode::Saturation;
        case computed::MixBlendMode::Color:       return krys::BlendMode::Color;
        case computed::MixBlendMode::Luminosity:  return krys::BlendMode::Luminosity;
        case computed::MixBlendMode::PlusLighter: return krys::BlendMode::PlusLighter;
      }
      krys_unreachable();
    }
  };
}
