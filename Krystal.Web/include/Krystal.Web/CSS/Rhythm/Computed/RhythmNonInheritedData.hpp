#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepAlign.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepInsert.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepRound.hpp"
#include "Krystal.Web/CSS/Rhythm/Computed/BlockStepSize.hpp"

namespace krys::web::css::computed
{
  struct RhythmNonInheritedData
  {
    computed::BlockStepAlign BlockStepAlign {InitialBlockStepAlign()};
    computed::BlockStepInsert BlockStepInsert {InitialBlockStepInsert()};
    computed::BlockStepRound BlockStepRound {InitialBlockStepRound()};
    computed::BlockStepSize BlockStepSize {InitialBlockStepSize()};

    KRYS_NODISCARD bool operator==(const RhythmNonInheritedData &) const noexcept = default;
  };
}
