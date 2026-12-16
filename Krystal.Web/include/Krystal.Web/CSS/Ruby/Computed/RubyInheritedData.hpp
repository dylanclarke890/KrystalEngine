#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyAlign.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyOverhang.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyPosition.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed values of CSS Ruby's properties, all of which are inherited.
  struct RubyInheritedData
  {
    computed::RubyAlign RubyAlign {InitialRubyAlign()};
    computed::RubyOverhang RubyOverhang {InitialRubyOverhang()};
    computed::RubyPosition RubyPosition {InitialRubyPosition()};

    KRYS_NODISCARD bool operator==(const RubyInheritedData &) const noexcept = default;
  };
}
