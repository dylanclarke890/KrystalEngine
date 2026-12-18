#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"

namespace krys::web::css::computed
{
  /// @see https://svgwg.org/svg2-draft/painting.html#StrokeLinecapProperty
  enum class StrokeLinecap : uint8
  {
    Butt,
    Round,
    Square,
  };

  consteval StrokeLinecap MaxEnumValue(StrokeLinecap) noexcept
  {
    return StrokeLinecap::Square;
  }

  consteval auto EnumKeywords(StrokeLinecap) noexcept
  {
    return KeywordTable<StrokeLinecap>({
      {StrokeLinecap::Butt, KeywordId::Butt},
      {StrokeLinecap::Round, KeywordId::Round},
      {StrokeLinecap::Square, KeywordId::Square},
    });
  }

  KRYS_NODISCARD constexpr StrokeLinecap InitialStrokeLinecap() noexcept
  {
    return StrokeLinecap::Butt;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::StrokeLinecap>
  {
    KRYS_NODISCARD constexpr krys::LineCap operator()(computed::StrokeLinecap value) const noexcept
    {
      switch (value)
      {
        case computed::StrokeLinecap::Butt:   return krys::LineCap::Butt;
        case computed::StrokeLinecap::Round:  return krys::LineCap::Round;
        case computed::StrokeLinecap::Square: return krys::LineCap::Square;
      }
      krys_unreachable();
    }
  };
}
