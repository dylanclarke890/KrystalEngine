#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Paint/StrokeStyle.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"

namespace krys::web::css::computed
{
  /// @see https://svgwg.org/svg2-draft/painting.html#StrokeLinejoinProperty
  enum class StrokeLinejoin : uint8
  {
    Miter,
    Round,
    Bevel,
  };

  consteval StrokeLinejoin MaxEnumValue(StrokeLinejoin) noexcept
  {
    return StrokeLinejoin::Bevel;
  }

  consteval auto EnumKeywords(StrokeLinejoin) noexcept
  {
    return KeywordTable<StrokeLinejoin>({
      {StrokeLinejoin::Miter, KeywordId::Miter},
      {StrokeLinejoin::Round, KeywordId::Round},
      {StrokeLinejoin::Bevel, KeywordId::Bevel},
    });
  }

  KRYS_NODISCARD constexpr StrokeLinejoin InitialStrokeLinejoin() noexcept
  {
    return StrokeLinejoin::Miter;
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::StrokeLinejoin>
  {
    KRYS_NODISCARD constexpr krys::LineJoin operator()(computed::StrokeLinejoin value) const noexcept
    {
      switch (value)
      {
        case computed::StrokeLinejoin::Miter: return krys::LineJoin::Miter;
        case computed::StrokeLinejoin::Round: return krys::LineJoin::Round;
        case computed::StrokeLinejoin::Bevel: return krys::LineJoin::Bevel;
      }
      krys_unreachable();
    }
  };
}
