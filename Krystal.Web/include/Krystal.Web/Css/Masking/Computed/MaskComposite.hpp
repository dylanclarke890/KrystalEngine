#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief How a mask layer combines with the layers below it.
  /// @see https://drafts.csswg.org/css-masking-1/#the-mask-composite
  // <compositing-operator> = add | subtract | intersect | exclude
  enum class MaskComposite : uint8
  {
    Add,
    Subtract,
    Intersect,
    Exclude,
  };

  consteval MaskComposite MaxEnumValue(MaskComposite) noexcept
  {
    return MaskComposite::Exclude;
  }

  consteval auto EnumKeywords(MaskComposite) noexcept
  {
    return KeywordTable<MaskComposite>({
      {MaskComposite::Add, KeywordId::Add},
      {MaskComposite::Subtract, KeywordId::Subtract},
      {MaskComposite::Intersect, KeywordId::Intersect},
      {MaskComposite::Exclude, KeywordId::Exclude},
    });
  }
}
