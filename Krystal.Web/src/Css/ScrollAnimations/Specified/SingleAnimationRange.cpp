#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/Css/Values/Generic/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"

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
  template struct SpecifiedType<CommaSeparated<SmallList<specified::SingleAnimationRange, 0>>>;
}
