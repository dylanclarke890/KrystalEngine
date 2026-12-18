#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Maths/CompositeOperation.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToPlatform.hpp"

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-animations-2/#animation-composition
  enum class AnimationComposition : uint8
  {
    Replace,
    Add,
    Accumulate,
  };

  consteval AnimationComposition MaxEnumValue(AnimationComposition) noexcept
  {
    return AnimationComposition::Accumulate;
  }

  consteval auto EnumKeywords(AnimationComposition) noexcept
  {
    return KeywordTable<AnimationComposition>({
      {AnimationComposition::Replace, KeywordId::Replace},
      {AnimationComposition::Add, KeywordId::Add},
      {AnimationComposition::Accumulate, KeywordId::Accumulate},
    });
  }
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<computed::AnimationComposition>
  {
    KRYS_NODISCARD constexpr krys::CompositeOperation
      operator()(computed::AnimationComposition value) const noexcept
    {
      switch (value)
      {
        case computed::AnimationComposition::Replace:    return krys::CompositeOperation::Replace;
        case computed::AnimationComposition::Add:        return krys::CompositeOperation::Add;
        case computed::AnimationComposition::Accumulate: return krys::CompositeOperation::Accumulate;
      }
      krys_unreachable();
    }
  };
}
