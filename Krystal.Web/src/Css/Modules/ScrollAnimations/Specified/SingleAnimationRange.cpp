#include "Krystal.Web/Css/Modules/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css::specified
{
  ValueId SingleAnimationRange::NameKeyword() const noexcept
  {
    return krys::SwitchOn(
      Value, [](keywords::Normal) { return ValueId::Normal; },
      [](const LengthPercentage<> &) { return ValueId::Invalid; }, [](const NamedAnimationRange &named)
      { return krys::SwitchOn(named.Name, [](auto keyword) { return keyword.Value; }); });
  }
}

namespace krys::web::css
{
  template struct SpecifiedType<specified::SingleAnimationRange>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationRange>>;
}
