#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyAlign.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyOverhang.hpp"
#include "Krystal.Web/CSS/Ruby/Computed/RubyPosition.hpp"

namespace krys::web::css::computed
{
  struct RubyInheritedData
  {
    computed::RubyAlign RubyAlign {InitialRubyAlign()};
    computed::RubyOverhang RubyOverhang {InitialRubyOverhang()};
    computed::RubyPosition RubyPosition {InitialRubyPosition()};

    KRYS_NODISCARD bool operator==(const RubyInheritedData &) const noexcept = default;
  };
}
