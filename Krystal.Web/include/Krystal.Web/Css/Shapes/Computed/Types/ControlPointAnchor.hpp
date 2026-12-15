#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  // <control-point-anchor> = start | end | origin
  // https://drafts.csswg.org/css-shapes-1/#typedef-shape-control-point-anchor
  enum class ControlPointAnchor : uint8
  {
    Start,
    End,
    Origin,
  };

  consteval ControlPointAnchor MaxEnumValue(ControlPointAnchor) noexcept
  {
    return ControlPointAnchor::Origin;
  }

  consteval auto EnumKeywords(ControlPointAnchor) noexcept
  {
    return KeywordTable<ControlPointAnchor>({
      {ControlPointAnchor::Start, KeywordId::Start},
      {ControlPointAnchor::End, KeywordId::End},
      {ControlPointAnchor::Origin, KeywordId::Origin},
    });
  }
}
