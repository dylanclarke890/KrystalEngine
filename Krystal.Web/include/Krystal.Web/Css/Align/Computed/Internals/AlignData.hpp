#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Align/Computed/AlignContent.hpp"
#include "Krystal.Web/Css/Align/Computed/AlignItems.hpp"
#include "Krystal.Web/Css/Align/Computed/AlignSelf.hpp"
#include "Krystal.Web/Css/Align/Computed/JustifyContent.hpp"
#include "Krystal.Web/Css/Align/Computed/JustifyItems.hpp"
#include "Krystal.Web/Css/Align/Computed/JustifySelf.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of an element's box alignment properties, stored together: every element has
  /// all six, and they're read together by layout.
  // https://drafts.csswg.org/css-align/#property-index
  struct AlignData
  {
    computed::AlignItems AlignItems;
    computed::AlignContent AlignContent;
    computed::AlignSelf AlignSelf;
    computed::JustifyItems JustifyItems;
    computed::JustifyContent JustifyContent;
    computed::JustifySelf JustifySelf;

    KRYS_NODISCARD bool operator==(const AlignData &) const noexcept = default;
  };
}
