#include "Krystal.Web/Css/Align/Specified/Alignment.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::AlignContent>;
  template struct SpecifiedType<specified::JustifyContent>;
  template struct SpecifiedType<specified::AlignSelf>;
  template struct SpecifiedType<specified::JustifySelf>;
  template struct SpecifiedType<specified::AlignItems>;
  template struct SpecifiedType<specified::JustifyItems>;
}
