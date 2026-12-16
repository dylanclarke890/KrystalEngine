#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Speech/Computed/SpeakAs.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Speech's properties, all of which are inherited.
  struct SpeechInheritedData
  {
    computed::SpeakAs SpeakAs {InitialSpeakAs()};

    KRYS_NODISCARD bool operator==(const SpeechInheritedData &) const noexcept = default;
  };
}
