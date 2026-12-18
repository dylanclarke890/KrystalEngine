#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignContent.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignItems.hpp"
#include "Krystal.Web/CSS/Align/Computed/AlignSelf.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifyContent.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifyItems.hpp"
#include "Krystal.Web/CSS/Align/Computed/JustifySelf.hpp"

namespace krys::web::css::computed
{
  struct AlignNonInheritedData
  {
    computed::AlignContent AlignContent {InitialAlignContent()};
    computed::AlignItems AlignItems {InitialAlignItems()};
    computed::AlignSelf AlignSelf {InitialAlignSelf()};
    computed::JustifyContent JustifyContent {InitialJustifyContent()};
    computed::JustifyItems JustifyItems {InitialJustifyItems()};
    computed::JustifySelf JustifySelf {InitialJustifySelf()};

    KRYS_NODISCARD constexpr bool operator==(const AlignNonInheritedData &) const noexcept = default;
  };
}
