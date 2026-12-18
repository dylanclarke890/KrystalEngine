#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/WritingModes/Computed/TextCombineUpright.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD constexpr web::StyleWritingMode InitialWritingMode() noexcept
  {
    return web::StyleWritingMode::HorizontalTb;
  }

  KRYS_NODISCARD constexpr text::TextDirection InitialDirection() noexcept
  {
    return text::TextDirection::LTR;
  }

  KRYS_NODISCARD constexpr web::TextOrientation InitialTextOrientation() noexcept
  {
    return web::TextOrientation::Mixed;
  }

  struct WritingModesInheritedData
  {
    web::WritingMode WritingMode {InitialWritingMode(), InitialDirection(), InitialTextOrientation()};
    TextCombineUpright TextCombine {InitialTextCombine()};

    KRYS_NODISCARD bool operator==(const WritingModesInheritedData &) const noexcept = default;
  };
}
