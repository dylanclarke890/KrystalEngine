#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Text/TextFlags.hpp"

namespace krys::web::css::computed
{
  /// @see https://svgwg.org/svg2-draft/painting.html#TextRenderingProperty
  enum class TextRendering : uint8
  {
    Auto,
    OptimizeSpeed,
    OptimizeLegibility,
    GeometricPrecision,
  };

  consteval TextRendering MaxEnumValue(TextRendering) noexcept
  {
    return TextRendering::GeometricPrecision;
  }

  consteval auto EnumKeywords(TextRendering) noexcept
  {
    return KeywordTable<TextRendering>({
      {TextRendering::Auto, KeywordId::Auto},
      {TextRendering::OptimizeSpeed, KeywordId::OptimizeSpeed},
      {TextRendering::OptimizeLegibility, KeywordId::OptimizeLegibility},
      {TextRendering::GeometricPrecision, KeywordId::GeometricPrecision},
    });
  }

  KRYS_NODISCARD constexpr TextRendering InitialTextRendering() noexcept
  {
    return TextRendering::Auto;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::TextRendering>
  {
    KRYS_NODISCARD constexpr web::TextRenderingMode operator()(computed::TextRendering value) const noexcept
    {
      switch (value)
      {
        case computed::TextRendering::Auto:               return web::TextRenderingMode::Auto;
        case computed::TextRendering::OptimizeSpeed:      return web::TextRenderingMode::OptimizeSpeed;
        case computed::TextRendering::OptimizeLegibility: return web::TextRenderingMode::OptimizeLegibility;
        case computed::TextRendering::GeometricPrecision: return web::TextRenderingMode::GeometricPrecision;
      }
      krys_unreachable();
    }
  };
}
