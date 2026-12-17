#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Speech/Computed/SpeakAs.hpp"

namespace krys::web::css::computed
{
  struct SpeechInheritedData
  {
    computed::SpeakAs SpeakAs {InitialSpeakAs()};

    KRYS_NODISCARD bool operator==(const SpeechInheritedData &) const noexcept = default;
  };
}
