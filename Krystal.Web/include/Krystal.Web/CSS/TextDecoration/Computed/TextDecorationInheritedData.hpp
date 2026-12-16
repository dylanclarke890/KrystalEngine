#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextDecorationSkipInk.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextEmphasisPosition.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextEmphasisStyle.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextShadow.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextUnderlineOffset.hpp"
#include "Krystal.Web/CSS/TextDecoration/Computed/TextUnderlinePosition.hpp"

namespace krys::web::css::computed
{
  KRYS_NODISCARD inline Color InitialTextEmphasisColor() noexcept
  {
    return keywords::Currentcolor {};
  }

  /// @brief The computed values of CSS Text Decoration's inherited properties.
  struct TextDecorationInheritedData
  {
    computed::TextDecorationSkipInk TextDecorationSkipInk {InitialTextDecorationSkipInk()};
    Color TextEmphasisColor {InitialTextEmphasisColor()};
    computed::TextEmphasisPosition TextEmphasisPosition {InitialTextEmphasisPosition()};
    computed::TextEmphasisStyle TextEmphasisStyle {InitialTextEmphasisStyle()};
    computed::TextShadow TextShadow {InitialTextShadow()};
    computed::TextUnderlineOffset TextUnderlineOffset {InitialTextUnderlineOffset()};
    computed::TextUnderlinePosition TextUnderlinePosition {InitialTextUnderlinePosition()};

    KRYS_NODISCARD bool operator==(const TextDecorationInheritedData &) const noexcept = default;
  };
}
